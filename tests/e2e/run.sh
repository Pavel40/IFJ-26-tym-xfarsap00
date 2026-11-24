#!/usr/bin/env bash
# AI-BEGIN 1
# Nástroj a model:(claude,sonnet5.5)
# Prompt:
# Napíš bash skript `tests/e2e/run.sh`, ktorý bude slúžiť na spúšťanie end-to-end testov kompilátora.
# Testy sa nachádzajú v priečinkoch `tests/e2e/ok`, `tests/e2e/err` a `tests/e2e/runtime`. Každý test obsahuje súbor `.sp` s programom a môže obsahovať aj súbory `.in` so vstupom, `.out` s očakávaným výstupom a `.rc` s očakávaným návratovým kódom.
# Skript by mal prejsť všetky testy a pri každom vykonať tieto kroky:
#
# 1. Spusti kompilátor pomocou príkazu `$COMPILER < NAZOV.sp > code`. Ak premenná `COMPILER` nie je nastavená, použi `./compiler`.
# 2. Postup závisí od priečinka. V `err` musí kompilátor skončiť s nenulovým návratovým kódom, ktorý sa zhoduje s hodnotou v súbore `.rc`; vtedy je test úspešný a interpret sa nespúšťa. Ak kompilátor uspeje alebo skončí s iným kódom, test zlyhá. V `ok` a `runtime` musí kompilácia prebehnúť úspešne (kód `0`), inak test zlyhá.
# 3. Ak kompilácia prebehne úspešne, spusti interpret pomocou `$IC26INT code < NAZOV.in > out`. Ak súbor `.in` neexistuje, použi ako vstup `/dev/null`. Predvolená hodnota premennej `IC26INT` je `ic26int`.
# 4. Skontroluj návratový kód interpretera. Musí sa zhodovať s hodnotou v `.rc`, prípadne s hodnotou `0`, ak súbor `.rc` neexistuje.
# 5. Ak existuje súbor `.out`, porovnaj ho s výstupom interpretera. Výstupy sa musia zhodovať presne. Ak súbor `.out` neexistuje, výstup interpretera musí byť prázdny.
# 6. Pri zlyhaní ukázať chybový výstup kompilátora (par riadkov).
#
# Pri každom teste vypíš, či prešiel (`PASS`) alebo zlyhal (`FAIL`), spolu s cestou k testu. Na konci vypíš celkový počet úspešných a neúspešných testov.
# Ak zlyhá aspoň jeden test, skript musí skončiť s návratovým kódom `1`. Inak skončí úspešne.
# Skript by mal podporovať aj voliteľný argument, pomocou ktorého sa dajú spúšťať iba testy, ktorých názov obsahuje zadaný filter. Ak filter nenájde žiadny test, skript vypíše hlášku a skončí s návratovým kódom `1`.
# End-to-end testy kompilátora.
#
# Použitie:  tests/e2e/run.sh [FILTER]
#   FILTER   voliteľný podreťazec; spustia sa len testy, ktorých cesta
#            (napr. "ok/hello.sp") ho obsahuje
#
# Premenné prostredia:
#   COMPILER   príkaz kompilátora (predvolene ./compiler)
#   IC26INT    príkaz interpretera (predvolene ic26int)
#
# Testy: tests/e2e/{ok,err,runtime}/NAZOV.sp s voliteľnými súbormi
#   NAZOV.in   vstup pre interpret (inak /dev/null)
#   NAZOV.out  očakávaný výstup interpretera (inak musí byť výstup prázdny)
#   NAZOV.rc   očakávaný návratový kód (v ok/runtime pre interpret, predvolene 0;
#              v err pre kompilátor)
#
# Návratový kód: 0 = všetky testy prešli, 1 = aspoň jeden zlyhal alebo
#                filter nenašiel žiadny test, 2 = chybné použitie / chýba kompilátor.

set -u

COMPILER=${COMPILER:-./compiler}
IC26INT=${IC26INT:-ic26int}
MAX_LINES=5   # koľko riadkov chybového výstupu sa ukáže pri zlyhaní

usage() {
    sed -n '19,24p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
}

case ${1:-} in
    -h|--help) usage; exit 0 ;;
esac
if [ $# -gt 1 ]; then
    usage >&2
    exit 2
fi
FILTER=${1:-}

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)

TMP=$(mktemp -d) || { echo "Nepodarilo sa vytvoriť dočasný priečinok" >&2; exit 2; }
trap 'rm -rf "$TMP"' EXIT
trap 'exit 130' INT TERM

if [ -t 1 ]; then
    GREEN=$'\033[32m'; RED=$'\033[31m'; RESET=$'\033[0m'
else
    GREEN=''; RED=''; RESET=''
fi

# Kompilátor je potrebný pri každom teste, takže jeho absenciu hlásime hneď.
read -r -a _compiler_words <<< "$COMPILER"
if [ "${#_compiler_words[@]}" -eq 0 ] || ! command -v "${_compiler_words[0]}" > /dev/null 2>&1; then
    echo "Kompilátor '$COMPILER' sa nenašiel alebo nie je spustiteľný (nastav premennú COMPILER)." >&2
    exit 2
fi

# Zobrazí prvých pár riadkov zo stdin odsadených pod výsledkom testu.
snippet() {
    head -n "$MAX_LINES" | cut -c1-200 | sed 's/^/      | /'
}

# Zobrazí prvých pár riadkov súboru (ak nie je prázdny) s nadpisom.
show_file() {
    local label=$1 file=$2
    [ -s "$file" ] || return 0
    printf '    %s:\n' "$label"
    snippet < "$file"
}

WHY=()          # dôvody zlyhania aktuálneho testu
SHOW_IERR=0     # ukázať stderr interpretera
SHOW_DIFF=0     # ukázať rozdiel vo výstupe

# Vykoná jeden test a naplní WHY (prázdne = úspech).
check_test() {
    local kind=$1 sp=$2
    local base=${sp%.sp}
    local in_file=$base.in out_file=$base.out rc_file=$base.rc
    local exp_rc=0 have_rc=0 crc irc input

    if [ -f "$rc_file" ]; then
        exp_rc=$(tr -d '[:space:]' < "$rc_file")
        have_rc=1
        if ! [[ $exp_rc =~ ^[0-9]+$ ]]; then
            WHY+=("neplatný obsah súboru ${rc_file##*/}: '$exp_rc'")
            return
        fi
    fi

    # 1. kompilácia
    # shellcheck disable=SC2086  # COMPILER môže obsahovať aj argumenty
    $COMPILER < "$sp" > "$CODE" 2> "$CERR"
    crc=$?

    # 2. err: kompilátor musí zlyhať a interpret sa nespúšťa
    if [ "$kind" = err ]; then
        if [ "$crc" -eq 0 ]; then
            WHY+=("kompilátor uspel (kód 0), očakávala sa chyba")
        elif [ "$have_rc" -eq 1 ] && [ "$crc" -ne "$exp_rc" ]; then
            WHY+=("kód kompilátora $crc, očakávaný $exp_rc")
        fi
        return
    fi

    # 2. ok/runtime: kompilácia musí uspieť
    if [ "$crc" -ne 0 ]; then
        WHY+=("kompilácia zlyhala (kód $crc)")
        return
    fi

    # 3. interpret
    input=/dev/null
    [ -f "$in_file" ] && input=$in_file
    # shellcheck disable=SC2086
    $IC26INT "$CODE" < "$input" > "$OUT" 2> "$IERR"
    irc=$?

    # 4. návratový kód interpretera
    if [ "$irc" -ne "$exp_rc" ]; then
        WHY+=("kód interpretera $irc, očakávaný $exp_rc")
        SHOW_IERR=1
    fi

    # 5. výstup interpretera
    if [ -f "$out_file" ]; then
        if ! cmp -s "$out_file" "$OUT"; then
            WHY+=("výstup sa nezhoduje so súborom ${out_file##*/}")
            SHOW_DIFF=1
        fi
    elif [ -s "$OUT" ]; then
        WHY+=("výstup mal byť prázdny (chýba ${out_file##*/})")
        SHOW_DIFF=1
    fi
}

run_test() {
    local kind=$1 sp=$2 rel=$3
    local base=${sp%.sp}

    CODE=$TMP/code CERR=$TMP/compiler.err OUT=$TMP/out IERR=$TMP/interp.err
    rm -f "$CODE" "$CERR" "$OUT" "$IERR"
    : > "$CERR"; : > "$OUT"; : > "$IERR"
    WHY=(); SHOW_IERR=0; SHOW_DIFF=0

    check_test "$kind" "$sp"
    TOTAL=$((TOTAL + 1))

    if [ "${#WHY[@]}" -eq 0 ]; then
        PASSED=$((PASSED + 1))
        printf '%sPASS%s %s\n' "$GREEN" "$RESET" "$rel"
        return
    fi

    # 6. pri zlyhaní ukázať dôvody a chybový výstup
    FAILED=$((FAILED + 1))
    printf '%sFAIL%s %s\n' "$RED" "$RESET" "$rel"
    local w
    for w in "${WHY[@]}"; do
        printf '    - %s\n' "$w"
    done
    show_file "stderr kompilátora" "$CERR"
    [ "$SHOW_IERR" -eq 1 ] && show_file "stderr interpretera" "$IERR"
    if [ "$SHOW_DIFF" -eq 1 ]; then
        if [ -f "$base.out" ]; then
            printf '    rozdiel (< očakávané, > skutočné):\n'
            diff -a "$base.out" "$OUT" | snippet
        else
            show_file "skutočný výstup" "$OUT"
        fi
    fi
}

TOTAL=0 PASSED=0 FAILED=0

for kind in ok err runtime; do
    for sp in "$SCRIPT_DIR/$kind"/*.sp; do
        [ -f "$sp" ] || continue
        rel=$kind/${sp##*/}
        if [ -n "$FILTER" ] && [[ $rel != *"$FILTER"* ]]; then
            continue
        fi
        run_test "$kind" "$sp" "$rel"
    done
done

if [ "$TOTAL" -eq 0 ]; then
    if [ -n "$FILTER" ]; then
        echo "Filter '$FILTER' nenašiel žiadny test."
    else
        echo "Nenašiel sa žiadny test v $SCRIPT_DIR/{ok,err,runtime}."
    fi
    exit 1
fi

echo
echo "Spolu: $TOTAL, úspešných: $PASSED, neúspešných: $FAILED"

[ "$FAILED" -eq 0 ]
# AI-END 1
