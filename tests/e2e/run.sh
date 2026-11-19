#!/usr/bin/env bash
# AI-BEGIN 1
# Nástroj a model:(claude,sonnet5.5)
# Prompt:
# Napíš bash skript `tests/e2e/run.sh`, ktorý bude slúžiť na spúšťanie end-to-end testov kompilátora.
# Testy sa nachádzajú v priečinkoch `tests/e2e/ok`, `tests/e2e/err` a `tests/e2e/runtime`. Každý test obsahuje súbor `.sp` s programom a môže obsahovať aj súbory `.in` so vstupom, `.out` s očakávaným výstupom a `.rc` s očakávaným návratovým kódom.
# Skript by mal prejsť všetky testy a pri každom vykonať tieto kroky:
#
# 1. Spusti kompilátor pomocou príkazu `$COMPILER < NAZOV.sp > code`. Ak premenná `COMPILER` nie je nastavená, použi `./compiler`.
# 2. Ak kompilátor skončí s nenulovým návratovým kódom, skontroluj, či sa zhoduje s hodnotou v súbore `.rc`. Ak áno, test je úspešný.
# 3. Ak kompilácia prebehne úspešne, spusti interpret pomocou `$IC26INT code < NAZOV.in > out`. Ak súbor `.in` neexistuje, použi ako vstup `/dev/null`. Predvolená hodnota premennej `IC26INT` je `ic26int`.
# 4. Skontroluj návratový kód interpretera. Musí sa zhodovať s hodnotou v `.rc`, prípadne s hodnotou `0`, ak súbor `.rc` neexistuje.
# 5. Ak existuje súbor `.out`, porovnaj ho s výstupom interpretera. Výstupy sa musia zhodovať presne.
# 6. Pri zlyhaní ukázať chybový výstup kompilátora (par riadkov).
#
# Pri každom teste vypíš, či prešiel (`PASS`) alebo zlyhal (`FAIL`), spolu s cestou k testu. Na konci vypíš celkový počet úspešných a neúspešných testov.
# Ak zlyhá aspoň jeden test, skript musí skončiť s návratovým kódom `1`. Inak skončí úspešne.
# Skript by mal podporovať aj voliteľný argument, pomocou ktorého sa dajú spúšťať iba testy, ktorých názov obsahuje zadaný filter.
#
# End-to-end testy kompilátora.
#
# Použitie:  tests/e2e/run.sh [FILTER]
#   FILTER   voliteľný podreťazec; spustia sa len testy, ktorých cesta
#            (napr. "ok/hello.sp") ho obsahuje
#
# Premenné prostredia:
#   COMPILER   príkaz kompilátora   (predvolene ./compiler)
#   IC26INT    príkaz interpretera  (predvolene ic26int)

COMPILER=${COMPILER:-./compiler}
IC26INT=${IC26INT:-ic26int}
FILTER=${1:-}

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
TEST_DIRS=(ok err runtime)

TMP=$(mktemp -d) || exit 1
trap 'rm -rf "$TMP"' EXIT

if [[ -t 1 ]]; then
    GREEN=$'\033[32m'; RED=$'\033[31m'; RESET=$'\033[0m'
else
    GREEN=""; RED=""; RESET=""
fi

pass_count=0
fail_count=0

indent() { sed 's/^/    /'; }

# fail <zobrazená cesta> <dôvod>
fail() {
    fail_count=$((fail_count + 1))
    echo "${RED}FAIL${RESET} $1"
    echo "  $2"
}

run_test() {
    local sp=$1
    local base=${sp%.sp}
    local shown=${sp#"$PWD"/}

    local rc_file=$base.rc in_file=$base.in out_file=$base.out
    local code=$TMP/code
    local compiler_err=$TMP/compiler.err
    local out=$TMP/out
    local interp_err=$TMP/interp.err

    rm -f "$code" "$compiler_err" "$out" "$interp_err"

    # Očakávaný návratový kód (predvolene 0)
    local expected_rc=0
    if [[ -f $rc_file ]]; then
        expected_rc=$(tr -d '[:space:]' < "$rc_file")
    fi

    # 1. Kompilácia
    $COMPILER < "$sp" > "$code" 2> "$compiler_err"
    local compiler_rc=$?

    # 2. Kompilátor zlyhal -> kód musí sedieť s .rc
    if [[ $compiler_rc -ne 0 ]]; then
        if [[ $compiler_rc == "$expected_rc" ]]; then
            pass_count=$((pass_count + 1))
            echo "${GREEN}PASS${RESET} $shown"
        else
            fail "$shown" "kompilátor skončil s kódom $compiler_rc, očakávaný kód: $expected_rc"
            if [[ -s $compiler_err ]]; then
                echo "  chybový výstup kompilátora:"
                head -n 5 "$compiler_err" | indent
            fi
        fi
        return
    fi

    # 3. Spustenie interpretera
    local input=/dev/null
    [[ -f $in_file ]] && input=$in_file
    $IC26INT "$code" < "$input" > "$out" 2> "$interp_err"
    local interp_rc=$?

    # 4. Návratový kód interpretera
    if [[ $interp_rc != "$expected_rc" ]]; then
        fail "$shown" "interpreter skončil s kódom $interp_rc, očakávaný kód: $expected_rc"
        if [[ -s $compiler_err ]]; then
            echo "  chybový výstup kompilátora:"
            head -n 5 "$compiler_err" | indent
        fi
        if [[ -s $interp_err ]]; then
            echo "  chybový výstup interpretera:"
            head -n 5 "$interp_err" | indent
        fi
        return
    fi

    # 5. Presné porovnanie výstupu
    if [[ -f $out_file ]] && ! cmp -s "$out_file" "$out"; then
        fail "$shown" "výstup sa líta od očakávaného (< očakávaný, > skutočný):"
        diff "$out_file" "$out" | head -n 10 | indent
        if [[ -s $compiler_err ]]; then
            echo "  chybový výstup kompilátora:"
            head -n 5 "$compiler_err" | indent
        fi
        return
    fi

    pass_count=$((pass_count + 1))
    echo "${GREEN}PASS${RESET} $shown"
}

for dir in "${TEST_DIRS[@]}"; do
    [[ -d $SCRIPT_DIR/$dir ]] || continue
    while IFS= read -r -d '' sp; do
        rel=${sp#"$SCRIPT_DIR"/}
        if [[ -n $FILTER && $rel != *"$FILTER"* ]]; then
            continue
        fi
        run_test "$sp"
    done < <(find "$SCRIPT_DIR/$dir" -type f -name '*.sp' -print0 | sort -z)
done

echo
echo "Úspešné: $pass_count, neúspešné: $fail_count"

[[ $fail_count -eq 0 ]]
# AI-END 1
