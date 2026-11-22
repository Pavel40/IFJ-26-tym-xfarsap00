// IFJ26 compiler
/**
 * @file test_lexer.c
 * @brief Unit tests of the lexer.
 * @author Gregor Kubacka (xkubacg00)
 */

#include <criterion/criterion.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "error.h"
#include "lexer.h"
#include "tokens.h"
// clang-format off
// AI-BEGIN 1
/* ------------------------------------------------------------------ */
/* AI tool and model: <claude, sonnet5.5>                                                    */
// Prompt used:
// Robím lexer pre prekladač jazyka podobného Scale a potrebujem k nemu napísať unit testy v Criterione.
//
// Testy budú v tests/unit/test_lexer.c.
//
// V projekte mám tokens.h, lexer.h a error.h. lexer.c neprikladám.
//
// Nižšie mám spísané veci, ktoré potrebujem otestovať. Drž sa toho, nepridávaj vlastné prípady a nemeň vstupy ani očakávané výsledky. Ak si všimneš nejakú chybu, tak ma na ňu upozorni, ale neopravuj ju sám.
//
// Všetky vstupy sú zapísané ako C string literály, čiže tak, ako budú priamo použité v C kóde. \n znamená nový riadok, \" predstavuje úvodzovku a \\ jedno spätné lomítko. Ak chcem vo vstupe jazyka escape sekvenciu \n, v C ju zapíšem ako \\n.
//
// Napríklad "\"\"" znamená prázdny string a očakávaný token je STR "". Vstup "\"a\\nb\"" má vrátiť STR "a\nb".
//
// Každý prípad daj do samostatného Criterion Test.
//
// Názvy testov si vymysli podľa vstupu a očakávaného výstupu. Píš ich po anglicky, v snake_case, krátko a výstižne. Každý názov musí byť jedinečný a malo by byť z neho jasné, čo sa testuje.
//
// Nad každým testom daj krátky komentár v angličtine.
//
// Používaj obyčajné cr_assert.
//
// Môžeš si spraviť pár jednoduchých pomocných funkcií, napríklad na vytvorenie vstupu pre lexer alebo na kontrolu ďalšieho tokenu. Pri každej napíš krátky komentár, čo robí.
//
// Nezabudni uvoľniť texty tokenov T_ID, T_STRING_LIT a T_INTERP_STRING, ktoré lexer alokuje. Platí to aj pri chybových testoch. Na konci každého testu zavolaj lexer_free.
//
// Po poslednom očakávanom tokene skontroluj aj T_EOF. Pri prázdnom vstupe alebo vstupe obsahujúcom iba komentár skontroluj len EOF.
//
// Používam tieto skrátené názvy:
//
// INT = T_INT_LIT
//
// DBL = T_DOUBLE_LIT
//
// STR = T_STRING_LIT
//
// ISTR = T_INTERP_STRING
//
// Ostatné názvy sú tokeny z tokens.h bez T_.
//
//
// Identifikátory a keywords
//
// Vstup: "bumpapa _yoo d5048 df4g_5h4"
// Očakávané:
// ID "bumpapa", ID "_yoo", ID "d5048", ID "df4g_5h4", EOL
//
// Vstup: "x"
// Očakávané:
// ID "x", EOL
//
// Vstup: "Foo foo Boo boo"
// Očakávané:
// ID "Foo", ID "foo", ID "Boo", ID "boo", EOL
//
// Vstup: "a1d2_3"
// Očakávané:
// ID "a1d2_3", EOL
//
// Vstup: "qwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwerty"
// Očakávané:
// ID "qwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwerty", EOL
//
// Vstup: "if(x)"
// Očakávané:
// KW_IF, LPAREN, ID "x", RPAREN, EOL
//
// Vstup: "a-b"
// Očakávané:
// ID "a", MINUS, ID "b", EOL
//
// Vstup: "def do Double else if import Int return String then Unit val var while Boolean case class extension for List match type"
// Očakávané:
// KW_DEF, KW_DO, KW_DOUBLE, KW_ELSE, KW_IF, KW_IMPORT, KW_INT, KW_RETURN, KW_STRING, KW_THEN, KW_UNIT, KW_VAL, KW_VAR, KW_WHILE, KW_BOOLEAN, KW_CASE, KW_CLASS, KW_EXTENSION, KW_FOR, KW_LIST, KW_MATCH, KW_TYPE, EOL
//
// Vstup: "true false"
// Očakávané:
// KW_TRUE, KW_FALSE, EOL
//
// Vstup: "if iff Int int"
// Očakávané:
// KW_IF, ID "iff", KW_INT, ID "int", EOL
//
// Vstup: "__"
// Očakávané:
// ID "__", EOL
//
//
// Čísla
//
// Vstup: "0"
// Očakávané:
// INT 0, EOL
//
// Vstup: "123456789"
// Očakávané:
// INT 123456789, EOL
//
// Vstup: "1_000_000"
// Očakávané:
// INT 1000000, EOL
//
// Vstup: "1.5"
// Očakávané:
// DBL 1.5, EOL
//
// Vstup: ".5"
// Očakávané:
// DBL 0.5, EOL
//
// Vstup: "0.5"
// Očakávané:
// DBL 0.5, EOL
//
// Vstup: "0."
// Očakávané:
// INT 0, DOT, EOL
//
// Vstup: "3.14"
// Očakávané:
// DBL 3.14, EOL
//
// Vstup: "1.5e3"
// Očakávané:
// DBL 1500, EOL
//
// Vstup: "1e5 1E+3 1e-3"
// Očakávané:
// DBL 100000, DBL 1000, DBL 0.001, EOL
//
// Vstup: "2e001"
// Očakávané:
// DBL 20, EOL
//
// Vstup: "1.5D 1e5d"
// Očakávané:
// DBL 1.5, DBL 100000, EOL
//
// Vstup: "1.5_5 1e1_0"
// Očakávané:
// DBL 1.55, DBL 10000000000, EOL
//
// Vstup: "-5"
// Očakávané:
// MINUS, INT 5, EOL
//
// Vstup: "-0"
// Očakávané:
// MINUS, INT 0, EOL
//
// Vstup: "1+2"
// Očakávané:
// INT 1, PLUS, INT 2, EOL
//
// Vstup: "12abc"
// Očakávané:
// INT 12, ID "abc", EOL
//
// Vstup: "0x10"
// Očakávané:
// INT 0, ID "x10", EOL
//
// Vstup: "1.2.3"
// Očakávané:
// DBL 1.2, DBL 0.3, EOL
//
// Vstup: "1."
// Očakávané:
// INT 1, DOT, EOL
//
// Vstup: "0e5"
// Očakávané:
// DBL 0, EOL
//
// Vstup: "1__0"
// Očakávané:
// INT 10, EOL
//
// Vstup: "007.5"
// Očakávané:
// DBL 7.5, EOL
//
// Vstup: "00e5"
// Očakávané:
// DBL 0, EOL
//
// Vstup: "12.floor"
// Očakávané:
// INT 12, DOT, ID "floor", EOL
//
// Vstup: "1d"
// Očakávané:
// INT 1, ID "d", EOL
//
//
// Stringy a komentáre
//
// Vstup: "\"\""
// Očakávané:
// STR "", EOL
//
// Vstup: "\"abc\""
// Očakávané:
// STR "abc", EOL
//
// Vstup: "\"a b; (c) // d\""
// Očakávané:
// STR "a b; (c) // d", EOL
//
// Vstup: "\"\\\\\""
// Očakávané:
// STR "\\", EOL
//
// Vstup: "\"\\\"\""
// Očakávané:
// STR "\"", EOL
//
// Vstup: "\"\\r\\t\""
// Očakávané:
// STR "\r\t", EOL
//
// Vstup: "\"a\" \"b\""
// Očakávané:
// STR "a", STR "b", EOL
//
// Vstup: "\"\"\"a\nb\"\"\""
// Očakávané:
// STR "a\nb", EOL
//
// Vstup: "\"\"\"a\\nb\"\"\""
// Očakávané:
// STR "a\\nb", EOL
//
// Vstup: "\"\"\"\"\"\""
// Očakávané:
// STR "", EOL
//
// Vstup: "\"\"\"a\"b\"\"c\"\"\""
// Očakávané:
// STR "a\"b\"\"c", EOL
//
// Vstup: "// c"
// Očakávané:
// žiadne tokeny
//
// Vstup: "a // c\nb"
// Očakávané:
// ID "a", EOL, ID "b", EOL
//
// Vstup: "a /* x /* y */ z */ b"
// Očakávané:
// ID "a", ID "b", EOL
//
// Vstup: "a /**/ b"
// Očakávané:
// ID "a", ID "b", EOL
//
// Vstup: "/* c */ a"
// Očakávané:
// ID "a", EOL
//
// Vstup: "/* c */"
// Očakávané:
// žiadne tokeny
//
// Vstup: "a / b a/b"
// Očakávané:
// ID "a", DIV, ID "b", ID "a", DIV, ID "b", EOL
//
// Vstup: "\"a\\nb\""
// Očakávané:
// STR "a\nb", EOL
//
// Vstup: "\"\"\"a\"\"\"\""
// Očakávané:
// STR "a\"", EOL
//
// Vstup: "a /* x */ b"
// Očakávané:
// ID "a", ID "b", EOL
//
// Vstup: "a /* x\ny */\nb"
// Očakávané:
// ID "a", EOL, ID "b", EOL
//
// Vstup: "a /* x\ny */ // c\nb"
// Očakávané:
// ID "a", EOL, ID "b", EOL
//
//
// Odsadenie a nové riadky
//
// Vstup: ""
// Očakávané:
// žiadne tokeny
//
// Vstup: "a\n\n\nb"
// Očakávané:
// ID "a", EOL, ID "b", EOL
//
// Vstup: "a\n \nb"
// Očakávané:
// ID "a", EOL, ID "b", EOL
//
// Vstup: "a\n// c\nb"
// Očakávané:
// ID "a", EOL, ID "b", EOL
//
// Vstup: "a\n  b\n    c\nd"
// Očakávané:
// ID "a", EOL, INDENT, ID "b", EOL, INDENT, ID "c", EOL, DEDENT, DEDENT, ID "d", EOL
//
// Vstup: "a\n  b\n    c\n  d"
// Očakávané:
// ID "a", EOL, INDENT, ID "b", EOL, INDENT, ID "c", EOL, DEDENT, ID "d", EOL, DEDENT
//
// Vstup: "a\n b\nc\n d"
// Očakávané:
// ID "a", EOL, INDENT, ID "b", EOL, DEDENT, ID "c", EOL, INDENT, ID "d", EOL, DEDENT
//
// Vstup: "a\n b"
// Očakávané:
// ID "a", EOL, INDENT, ID "b", EOL, DEDENT
//
// Vstup: "if x then\n a\nelse\n b"
// Očakávané:
// KW_IF, ID "x", KW_THEN, EOL, INDENT, ID "a", EOL, DEDENT, KW_ELSE, EOL, INDENT, ID "b", EOL, DEDENT
//
// Vstup: "a\tb"
// Očakávané:
// ID "a", ID "b", EOL
//
// Vstup: "a\n\t\nb"
// Očakávané:
// ID "a", EOL, ID "b", EOL
//
// Vstup: "f(a)\nb"
// Očakávané:
// ID "f", LPAREN, ID "a", RPAREN, EOL, ID "b", EOL
//
// Vstup: "[1,\n2]"
// Očakávané:
// LBRACKET, INT 1, COMMA, INT 2, RBRACKET, EOL
//
// Vstup: "f(g(a,\nb),\nc)"
// Očakávané:
// ID "f", LPAREN, ID "g", LPAREN, ID "a", COMMA, ID "b", RPAREN, COMMA, ID "c", RPAREN, EOL
//
// Vstup: "a\r\nb"
// Očakávané:
// ID "a", EOL, ID "b", EOL
//
// Vstup: "a\n/* c */ b"
// Očakávané:
// ID "a", EOL, ID "b", EOL
//
// Vstup: "a\n /* c */ b"
// Očakávané:
// ID "a", EOL, INDENT, ID "b", EOL, DEDENT
//
// Vstup: "a\n b\nc"
// Očakávané:
// ID "a", EOL, INDENT, ID "b", EOL, DEDENT, ID "c", EOL
//
// Vstup: "f(a,\n b)"
// Očakávané:
// ID "f", LPAREN, ID "a", COMMA, ID "b", RPAREN, EOL
//
//
// Operátory a ostatné znaky
//
// Vstup: "+ - * / = < > ( ) [ ] , ; : ."
// Očakávané:
// PLUS, MINUS, MUL, DIV, ASSIGN, LT, GT, LPAREN, RPAREN, LBRACKET, RBRACKET, COMMA, SEMICOLON, COLON, DOT, EOL
//
// Vstup: "== != <= >="
// Očakávané:
// EQ, NEQ, LTE, GTE, EOL
//
// Vstup: "a==b a!=b"
// Očakávané:
// ID "a", EQ, ID "b", ID "a", NEQ, ID "b", EOL
//
// Vstup: "<== === !=="
// Očakávané:
// LTE, ASSIGN, EQ, ASSIGN, NEQ, ASSIGN, EOL
//
// Vstup: "a+-b"
// Očakávané:
// ID "a", PLUS, MINUS, ID "b", EOL
//
// Vstup: "()"
// Očakávané:
// LPAREN, RPAREN, EOL
//
// Vstup: "a;b"
// Očakávané:
// ID "a", SEMICOLON, ID "b", EOL
//
// Vstup: "@main"
// Očakávané:
// AT_MAIN, EOL
//
// Vstup: "import ifj26.*"
// Očakávané:
// KW_IMPORT, ID "ifj26", DOT, MUL, EOL
//
// Vstup: "val x: Int = 5"
// Očakávané:
// KW_VAL, ID "x", COLON, KW_INT, ASSIGN, INT 5, EOL
//
// Vstup: "a<=b"
// Očakávané:
// ID "a", LTE, ID "b", EOL
//
// Vstup: "x<-1"
// Očakávané:
// ID "x", LEFT_ARROW, INT 1, EOL
//
//
// Rozšírenia
//
// Vstup: "!a && b || !c"
// Očakávané:
// NOT, ID "a", AND, ID "b", OR, NOT, ID "c", EOL
//
// Vstup: "true && false"
// Očakávané:
// KW_TRUE, AND, KW_FALSE, EOL
//
// Vstup: "x.floor.toInt"
// Očakávané:
// ID "x", DOT, ID "floor", DOT, ID "toInt", EOL
//
// Vstup: "\"abc\".length"
// Očakávané:
// STR "abc", DOT, ID "length", EOL
//
// Vstup: "1.5.floor"
// Očakávané:
// DBL 1.5, DOT, ID "floor", EOL
//
// Vstup: "for i <- 1 to 10 by 2 do"
// Očakávané:
// KW_FOR, ID "i", LEFT_ARROW, INT 1, ID "to", INT 10, ID "by", INT 2, KW_DO, EOL
//
// Vstup: "val to = 1"
// Očakávané:
// KW_VAL, ID "to", ASSIGN, INT 1, EOL
//
// Vstup: "for\n i <- 0 until n\n if i != 3\ndo\n print(i)"
// Očakávané:
// KW_FOR, EOL, INDENT, ID "i", LEFT_ARROW, INT 0, ID "until", ID "n", EOL, KW_IF, ID "i", NEQ, INT 3, EOL, DEDENT, KW_DO, EOL, INDENT, ID "print", LPAREN, ID "i", RPAREN, EOL, DEDENT
//
// Vstup: "List(1, 2)"
// Očakávané:
// KW_LIST, LPAREN, INT 1, COMMA, INT 2, RPAREN, EOL
//
// Vstup: "val e: List[Int] = List()"
// Očakávané:
// KW_VAL, ID "e", COLON, KW_LIST, LBRACKET, KW_INT, RBRACKET, ASSIGN, KW_LIST, LPAREN, RPAREN, EOL
//
// Vstup: "a ++ b a++b"
// Očakávané:
// ID "a", PLUS_PLUS, ID "b", ID "a", PLUS_PLUS, ID "b", EOL
//
// Vstup: "List.range(1, 10)"
// Očakávané:
// KW_LIST, DOT, ID "range", LPAREN, INT 1, COMMA, INT 10, RPAREN, EOL
//
// Vstup: "(1 to 5).toList"
// Očakávané:
// LPAREN, INT 1, ID "to", INT 5, RPAREN, DOT, ID "toList", EOL
//
// Vstup: "f(g(1), 2)"
// Očakávané:
// ID "f", LPAREN, ID "g", LPAREN, INT 1, RPAREN, COMMA, INT 2, RPAREN, EOL
//
// Vstup: "val a = if x < 0 then 0 - x else x"
// Očakávané:
// KW_VAL, ID "a", ASSIGN, KW_IF, ID "x", LT, INT 0, KW_THEN, INT 0, MINUS, ID "x", KW_ELSE, ID "x", EOL
//
//
// Interpolované stringy
//
// Vstup: "s\"a$x\""
// Očakávané:
// ISTR "a$x", EOL
//
// Vstup: "s\"Hello ${name}!\""
// Očakávané:
// ISTR "Hello ${name}!", EOL
//
// Vstup: "s\"\""
// Očakávané:
// ISTR "", EOL
//
// Vstup: "s\"\"\"a$x\nb\"\"\""
// Očakávané:
// ISTR "a$x\nb", EOL
//
// Vstup: "s\"a\\nb\""
// Očakávané:
// ISTR "a\nb", EOL
//
// Vstup: "s\"a\\\"b\""
// Očakávané:
// ISTR "a\"b", EOL
//
// Vstup: "s \"a\""
// Očakávané:
// ID "s", STR "a", EOL
//
//
// Chybové vstupy
//
// Všetky vstupy nižšie majú skončiť lexikálnou chybou ERR_LEX. Túto hodnotu nastav pri každom z nich cez .exit_code = ERR_LEX.
//
// Každý vstup daj do samostatného jednoriadkového Criterion testu.
//
// "00"
//
// "012"
//
// "1e"
//
// "1e+"
//
// "1_a"
//
// "\"a\nb\""
//
// "\"\\q\""
//
// "\"abc\\"
//
// "/* abc"
//
// "/* a /* b */"
//
// "\\"
//
// "&"
//
// "|"
//
// "`"
//
// "{"
//
// "}"
//
// "%"
//
// "#"
//
// "@"
//
// "@ main"
//
// "\ta"
//
// "a\n\t/* c */ b"
//
// "a /* x\ny */ b" // project decision
//
// "_"
//
// "\"abc"
//
// "\""
//
// "\"\"\"a\""
//
// "01"
//
// "00_1"
//
// "0_a"
//
// "007."
//
// "1.5_a"
//
// "1_"
//
// "@x"
//
// "@aaaaaaaaaaaaaaaaaaaaaaaa"
//
// "a /* x\ny */ /b"
//
// "a\n\tb"
//
// "a\n    b\n  c"
//
// "$"
//
// "s\"abc"
//
// "s\"a\nb\""
//
// "s\"\"\"a\""
//
// "1e1_a"
//
// "\"\"\"abc"
//
// "\"\"\"a\"\""
//
//
// Na konci mi pošli celý obsah tests/unit/test_lexer.c, aby som ho mohol rovno skopírovať do projektu.
//
// Chcem, aby bol kód jednoduchý a prehľadný, bez zbytočne veľa pomocných funkcií. Hlavne zachovaj všetky uvedené vstupy a očakávané tokeny.
/* ------------------------------------------------------------------ */
// clang-format on

// Creates a lexer that reads from a temporary file containing `src`.
static void setup_lexer(lexer_t* lx, const char* src) {
  FILE* f = tmpfile();
  cr_assert_not_null(f);
  fputs(src, f);
  rewind(f);
  lexer_init(lx, f);
}

// Checks that the next token has the given type and carries no value.
static void expect_tok(lexer_t* lx, token_type_t type) {
  token_t t = get_next_token(lx);
  cr_assert(t.type == type, "expected token type %d, got %d", type, t.type);
}

// Checks the next token (T_ID, T_STRING_LIT or T_INTERP_STRING) and its text, then frees the text.
static void expect_text(lexer_t* lx, token_type_t type, const char* text) {
  token_t t = get_next_token(lx);
  cr_assert(t.type == type, "expected token type %d, got %d", type, t.type);
  cr_assert_not_null(t.value.string_value);
  cr_assert(strcmp(t.value.string_value, text) == 0, "expected text '%s', got '%s'", text, t.value.string_value);
  free(t.value.string_value);
}

// Checks that the next token is T_INT_LIT with the given value.
static void expect_int(lexer_t* lx, long long value) {
  token_t t = get_next_token(lx);
  cr_assert(t.type == T_INT_LIT, "expected T_INT_LIT, got %d", t.type);
  cr_assert(t.value.int_value == value, "expected %lld, got %lld", value, t.value.int_value);
}

// Checks that the next token is T_DOUBLE_LIT with the given value (relative tolerance 1e-9).
static void expect_dbl(lexer_t* lx, double value) {
  token_t t = get_next_token(lx);
  cr_assert(t.type == T_DOUBLE_LIT, "expected T_DOUBLE_LIT, got %d", t.type);
  double scale = fabs(value) > 1.0 ? fabs(value) : 1.0;
  cr_assert(fabs(t.value.double_value - value) <= 1e-9 * scale, "expected %g, got %g", value, t.value.double_value);
}

// Checks that the input ended (T_EOF), then closes the input and frees the lexer.
static void finish_lexer(lexer_t* lx) {
  expect_tok(lx, T_EOF);
  fclose(lx->input);
  lexer_free(lx);
}

// Reads all tokens of `src` (freeing their texts); the lexer is expected to exit with ERR_LEX.
static void lex_error(const char* src) {
  lexer_t lx;
  setup_lexer(&lx, src);
  for (;;) {
    token_t t = get_next_token(&lx);
    if (t.type == T_ID || t.type == T_STRING_LIT || t.type == T_INTERP_STRING) {
      free(t.value.string_value);
    }
    if (t.type == T_EOF) {
      break;
    }
  }
  fclose(lx.input);
  lexer_free(&lx);
}

/* ------------------------------------------------------------------ */
/* Identifiers and keywords                                           */
/* ------------------------------------------------------------------ */

// Four identifiers with letters, digits and underscores.
Test(lexer_identifiers, four_mixed_identifiers) {
  lexer_t lx;
  setup_lexer(&lx, "bumpapa _yoo d5048 df4g_5h4");
  expect_text(&lx, T_ID, "bumpapa");
  expect_text(&lx, T_ID, "_yoo");
  expect_text(&lx, T_ID, "d5048");
  expect_text(&lx, T_ID, "df4g_5h4");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A single-letter identifier.
Test(lexer_identifiers, single_letter_identifier) {
  lexer_t lx;
  setup_lexer(&lx, "x");
  expect_text(&lx, T_ID, "x");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Identifiers are case sensitive.
Test(lexer_identifiers, case_sensitive_identifiers) {
  lexer_t lx;
  setup_lexer(&lx, "Foo foo Boo boo");
  expect_text(&lx, T_ID, "Foo");
  expect_text(&lx, T_ID, "foo");
  expect_text(&lx, T_ID, "Boo");
  expect_text(&lx, T_ID, "boo");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// An identifier mixing letters, digits and underscores.
Test(lexer_identifiers, identifier_with_digits_and_underscore) {
  lexer_t lx;
  setup_lexer(&lx, "a1d2_3");
  expect_text(&lx, T_ID, "a1d2_3");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A very long identifier is returned whole.
Test(lexer_identifiers, very_long_identifier) {
  lexer_t lx;
  setup_lexer(&lx, "qwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwerty");
  expect_text(&lx, T_ID, "qwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwertyqwerty");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A keyword directly followed by a parenthesis.
Test(lexer_identifiers, keyword_if_before_paren) {
  lexer_t lx;
  setup_lexer(&lx, "if(x)");
  expect_tok(&lx, T_KW_IF);
  expect_tok(&lx, T_LPAREN);
  expect_text(&lx, T_ID, "x");
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A minus sign without spaces ends an identifier.
Test(lexer_identifiers, identifier_minus_identifier) {
  lexer_t lx;
  setup_lexer(&lx, "a-b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_MINUS);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// All keywords and type names are recognized.
Test(lexer_identifiers, all_keywords) {
  lexer_t lx;
  setup_lexer(&lx,
              "def do Double else if import Int return String then Unit val var while Boolean case class extension for "
              "List match type");
  expect_tok(&lx, T_KW_DEF);
  expect_tok(&lx, T_KW_DO);
  expect_tok(&lx, T_KW_DOUBLE);
  expect_tok(&lx, T_KW_ELSE);
  expect_tok(&lx, T_KW_IF);
  expect_tok(&lx, T_KW_IMPORT);
  expect_tok(&lx, T_KW_INT);
  expect_tok(&lx, T_KW_RETURN);
  expect_tok(&lx, T_KW_STRING);
  expect_tok(&lx, T_KW_THEN);
  expect_tok(&lx, T_KW_UNIT);
  expect_tok(&lx, T_KW_VAL);
  expect_tok(&lx, T_KW_VAR);
  expect_tok(&lx, T_KW_WHILE);
  expect_tok(&lx, T_KW_BOOLEAN);
  expect_tok(&lx, T_KW_CASE);
  expect_tok(&lx, T_KW_CLASS);
  expect_tok(&lx, T_KW_EXTENSION);
  expect_tok(&lx, T_KW_FOR);
  expect_tok(&lx, T_KW_LIST);
  expect_tok(&lx, T_KW_MATCH);
  expect_tok(&lx, T_KW_TYPE);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Boolean literals are keywords.
Test(lexer_identifiers, true_and_false_keywords) {
  lexer_t lx;
  setup_lexer(&lx, "true false");
  expect_tok(&lx, T_KW_TRUE);
  expect_tok(&lx, T_KW_FALSE);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Longer words and wrong-case words are identifiers, not keywords.
Test(lexer_identifiers, keyword_prefix_and_wrong_case_are_identifiers) {
  lexer_t lx;
  setup_lexer(&lx, "if iff Int int");
  expect_tok(&lx, T_KW_IF);
  expect_text(&lx, T_ID, "iff");
  expect_tok(&lx, T_KW_INT);
  expect_text(&lx, T_ID, "int");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A lone underscore is not an ID, it is returned as a token.
Test(lexer_identifiers, lone_underscore_is_token) {
  lexer_t lx;
  setup_lexer(&lx, "_");
  expect_tok(&lx, T_UNDERSCORE);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Two underscores form a valid identifier.
Test(lexer_identifiers, double_underscore_identifier) {
  lexer_t lx;
  setup_lexer(&lx, "__");
  expect_text(&lx, T_ID, "__");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

/* ------------------------------------------------------------------ */
/* Numbers                                                            */
/* ------------------------------------------------------------------ */

// Integer zero.
Test(lexer_numbers, int_zero) {
  lexer_t lx;
  setup_lexer(&lx, "0");
  expect_int(&lx, 0);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A plain multi-digit integer.
Test(lexer_numbers, int_123456789) {
  lexer_t lx;
  setup_lexer(&lx, "123456789");
  expect_int(&lx, 123456789);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Underscores between digits are ignored.
Test(lexer_numbers, int_with_underscores) {
  lexer_t lx;
  setup_lexer(&lx, "1_000_000");
  expect_int(&lx, 1000000);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A simple decimal number.
Test(lexer_numbers, double_1_5) {
  lexer_t lx;
  setup_lexer(&lx, "1.5");
  expect_dbl(&lx, 1.5);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A decimal number without the integer part.
Test(lexer_numbers, double_leading_dot_5) {
  lexer_t lx;
  setup_lexer(&lx, ".5");
  expect_dbl(&lx, 0.5);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A decimal number with a zero integer part.
Test(lexer_numbers, double_0_5) {
  lexer_t lx;
  setup_lexer(&lx, "0.5");
  expect_dbl(&lx, 0.5);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A dot without fraction digits is a separate DOT token (zero).
Test(lexer_numbers, int_0_then_dot) {
  lexer_t lx;
  setup_lexer(&lx, "0.");
  expect_int(&lx, 0);
  expect_tok(&lx, T_DOT);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Another simple decimal number.
Test(lexer_numbers, double_3_14) {
  lexer_t lx;
  setup_lexer(&lx, "3.14");
  expect_dbl(&lx, 3.14);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A decimal number with an exponent.
Test(lexer_numbers, double_1_5e3) {
  lexer_t lx;
  setup_lexer(&lx, "1.5e3");
  expect_dbl(&lx, 1500);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Exponent forms: e, E+ and e-.
Test(lexer_numbers, doubles_exponent_forms) {
  lexer_t lx;
  setup_lexer(&lx, "1e5 1E+3 1e-3");
  expect_dbl(&lx, 100000);
  expect_dbl(&lx, 1000);
  expect_dbl(&lx, 0.001);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Leading zeros in the exponent are allowed.
Test(lexer_numbers, double_exponent_leading_zeros_2e001) {
  lexer_t lx;
  setup_lexer(&lx, "2e001");
  expect_dbl(&lx, 20);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The D / d suffix is accepted on doubles.
Test(lexer_numbers, doubles_with_d_suffix) {
  lexer_t lx;
  setup_lexer(&lx, "1.5D 1e5d");
  expect_dbl(&lx, 1.5);
  expect_dbl(&lx, 100000);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Underscores are allowed in the fraction and in the exponent.
Test(lexer_numbers, doubles_with_underscores) {
  lexer_t lx;
  setup_lexer(&lx, "1.5_5 1e1_0");
  expect_dbl(&lx, 1.55);
  expect_dbl(&lx, 10000000000.0);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A minus sign is a separate token, not part of the number.
Test(lexer_numbers, minus_then_int_5) {
  lexer_t lx;
  setup_lexer(&lx, "-5");
  expect_tok(&lx, T_MINUS);
  expect_int(&lx, 5);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A minus sign before zero is a separate token.
Test(lexer_numbers, minus_then_int_0) {
  lexer_t lx;
  setup_lexer(&lx, "-0");
  expect_tok(&lx, T_MINUS);
  expect_int(&lx, 0);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Addition of two integers without spaces.
Test(lexer_numbers, int_plus_int) {
  lexer_t lx;
  setup_lexer(&lx, "1+2");
  expect_int(&lx, 1);
  expect_tok(&lx, T_PLUS);
  expect_int(&lx, 2);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A member after an integer: the dot is not a part of the number.
Test(lexer_numbers, int_dot_member) {
  lexer_t lx;
  setup_lexer(&lx, "12.toString");
  expect_int(&lx, 12);
  expect_tok(&lx, T_DOT);
  expect_text(&lx, T_ID, "toString");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A second dot starts a new double without the integer part.
Test(lexer_numbers, double_1_2_then_double_0_3) {
  lexer_t lx;
  setup_lexer(&lx, "1.2.3");
  expect_dbl(&lx, 1.2);
  expect_dbl(&lx, 0.3);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A dot without fraction digits is a separate DOT token (one).
Test(lexer_numbers, int_1_then_dot) {
  lexer_t lx;
  setup_lexer(&lx, "1.");
  expect_int(&lx, 1);
  expect_tok(&lx, T_DOT);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Zero with an exponent is a double.
Test(lexer_numbers, double_0e5) {
  lexer_t lx;
  setup_lexer(&lx, "0e5");
  expect_dbl(&lx, 0);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Consecutive underscores between digits are ignored.
Test(lexer_numbers, int_with_double_underscore) {
  lexer_t lx;
  setup_lexer(&lx, "1__0");
  expect_int(&lx, 10);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Leading zeros are allowed in the integer part of a double.
Test(lexer_numbers, double_leading_zeros_007_5) {
  lexer_t lx;
  setup_lexer(&lx, "007.5");
  expect_dbl(&lx, 7.5);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Leading zeros are allowed before an exponent.
Test(lexer_numbers, double_leading_zeros_00e5) {
  lexer_t lx;
  setup_lexer(&lx, "00e5");
  expect_dbl(&lx, 0);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A method call on an integer: integer, dot, identifier.
Test(lexer_numbers, int_12_dot_identifier_floor) {
  lexer_t lx;
  setup_lexer(&lx, "12.floor");
  expect_int(&lx, 12);
  expect_tok(&lx, T_DOT);
  expect_text(&lx, T_ID, "floor");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

/* ------------------------------------------------------------------ */
/* Strings and comments                                               */
/* ------------------------------------------------------------------ */

// An empty string literal.
Test(lexer_strings, empty_string) {
  lexer_t lx;
  setup_lexer(&lx, "\"\"");
  expect_text(&lx, T_STRING_LIT, "");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A simple string literal.
Test(lexer_strings, simple_string_abc) {
  lexer_t lx;
  setup_lexer(&lx, "\"abc\"");
  expect_text(&lx, T_STRING_LIT, "abc");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Special characters and a comment start inside a string are plain text.
Test(lexer_strings, string_with_special_chars_and_comment_start) {
  lexer_t lx;
  setup_lexer(&lx, "\"a b; (c) // d\"");
  expect_text(&lx, T_STRING_LIT, "a b; (c) // d");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The escape sequence for a backslash.
Test(lexer_strings, string_escaped_backslash) {
  lexer_t lx;
  setup_lexer(&lx, "\"\\\\\"");
  expect_text(&lx, T_STRING_LIT, "\\");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The escape sequence for a double quote.
Test(lexer_strings, string_escaped_quote) {
  lexer_t lx;
  setup_lexer(&lx, "\"\\\"\"");
  expect_text(&lx, T_STRING_LIT, "\"");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The escape sequences \r and \t.
Test(lexer_strings, string_escaped_cr_and_tab) {
  lexer_t lx;
  setup_lexer(&lx, "\"\\r\\t\"");
  expect_text(&lx, T_STRING_LIT, "\r\t");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Two string literals separated by a space.
Test(lexer_strings, two_strings_a_and_b) {
  lexer_t lx;
  setup_lexer(&lx, "\"a\" \"b\"");
  expect_text(&lx, T_STRING_LIT, "a");
  expect_text(&lx, T_STRING_LIT, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A multi-line string may contain a real newline.
Test(lexer_strings, multiline_string_with_newline) {
  lexer_t lx;
  setup_lexer(&lx, "\"\"\"a\nb\"\"\"");
  expect_text(&lx, T_STRING_LIT, "a\nb");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// In a multi-line string, \n is not an escape sequence and stays as two characters.
Test(lexer_strings, multiline_string_backslash_n_stays_raw) {
  lexer_t lx;
  setup_lexer(&lx, "\"\"\"a\\nb\"\"\"");
  expect_text(&lx, T_STRING_LIT, "a\\nb");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// An empty multi-line string.
Test(lexer_strings, multiline_empty_string) {
  lexer_t lx;
  setup_lexer(&lx, "\"\"\"\"\"\"");
  expect_text(&lx, T_STRING_LIT, "");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Single and double quotes inside a multi-line string are kept.
Test(lexer_strings, multiline_string_with_inner_quotes) {
  lexer_t lx;
  setup_lexer(&lx, "\"\"\"a\"b\"\"c\"\"\"");
  expect_text(&lx, T_STRING_LIT, "a\"b\"\"c");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A comment alone produces no tokens, only EOF.
Test(lexer_comments, line_comment_only) {
  lexer_t lx;
  setup_lexer(&lx, "// c");
  finish_lexer(&lx);
}

// A line comment ends at the newline.
Test(lexer_comments, line_comment_between_lines) {
  lexer_t lx;
  setup_lexer(&lx, "a // c\nb");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Block comments can be nested.
Test(lexer_comments, nested_block_comment) {
  lexer_t lx;
  setup_lexer(&lx, "a /* x /* y */ z */ b");
  expect_text(&lx, T_ID, "a");
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// An empty block comment.
Test(lexer_comments, empty_block_comment) {
  lexer_t lx;
  setup_lexer(&lx, "a /**/ b");
  expect_text(&lx, T_ID, "a");
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A block comment at the start of the line.
Test(lexer_comments, block_comment_before_identifier) {
  lexer_t lx;
  setup_lexer(&lx, "/* c */ a");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A block comment alone produces no tokens, only EOF.
Test(lexer_comments, block_comment_only) {
  lexer_t lx;
  setup_lexer(&lx, "/* c */");
  finish_lexer(&lx);
}

// A single slash is division, with or without spaces.
Test(lexer_comments, division_is_not_comment) {
  lexer_t lx;
  setup_lexer(&lx, "a / b a/b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_DIV);
  expect_text(&lx, T_ID, "b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_DIV);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The escape sequence \n in a normal string becomes a newline.
Test(lexer_strings, string_escaped_newline) {
  lexer_t lx;
  setup_lexer(&lx, "\"a\\nb\"");
  expect_text(&lx, T_STRING_LIT, "a\nb");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A multi-line string may end with a quote right before the closing quotes.
Test(lexer_strings, multiline_string_ending_with_quote) {
  lexer_t lx;
  setup_lexer(&lx, "\"\"\"a\"\"\"\"");
  expect_text(&lx, T_STRING_LIT, "a\"");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A block comment between two identifiers.
Test(lexer_comments, block_comment_between_identifiers) {
  lexer_t lx;
  setup_lexer(&lx, "a /* x */ b");
  expect_text(&lx, T_ID, "a");
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A multi-line block comment that ends at the end of its line.
Test(lexer_comments, multiline_block_comment_then_newline) {
  lexer_t lx;
  setup_lexer(&lx, "a /* x\ny */\nb");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A multi-line block comment followed by a line comment.
Test(lexer_comments, multiline_block_comment_then_line_comment) {
  lexer_t lx;
  setup_lexer(&lx, "a /* x\ny */ // c\nb");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Two block comments in a row, the first one contains a newline.
Test(lexer_comments, two_multiline_block_comments) {
  lexer_t lx;
  setup_lexer(&lx, "a /* x\ny */ /* c\nd */\nb");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A single-line block comment after a multi-line one.
Test(lexer_comments, block_comment_after_multiline_block_comment) {
  lexer_t lx;
  setup_lexer(&lx, "a /* x\ny */ /* c */\nb");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A continuation line inside brackets is indented more than the start of its statement.
Test(lexer_layout, bracket_continuation_indented) {
  lexer_t lx;
  setup_lexer(&lx, "f(1,\n  2)");
  expect_text(&lx, T_ID, "f");
  expect_tok(&lx, T_LPAREN);
  expect_int(&lx, 1);
  expect_tok(&lx, T_COMMA);
  expect_int(&lx, 2);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A closing bracket on its own line is not checked for the indentation.
Test(lexer_layout, closing_bracket_on_its_own_line) {
  lexer_t lx;
  setup_lexer(&lx, "f(\n  1,\n)");
  expect_text(&lx, T_ID, "f");
  expect_tok(&lx, T_LPAREN);
  expect_int(&lx, 1);
  expect_tok(&lx, T_COMMA);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// An empty line and a comment line inside brackets are ignored.
Test(lexer_layout, empty_and_comment_line_inside_brackets) {
  lexer_t lx;
  setup_lexer(&lx, "f(1,\n\n  // c\n  2)");
  expect_text(&lx, T_ID, "f");
  expect_tok(&lx, T_LPAREN);
  expect_int(&lx, 1);
  expect_tok(&lx, T_COMMA);
  expect_int(&lx, 2);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

/* ------------------------------------------------------------------ */
/* Indentation and newlines                                           */
/* ------------------------------------------------------------------ */

// Empty input produces only EOF.
Test(lexer_layout, empty_input) {
  lexer_t lx;
  setup_lexer(&lx, "");
  finish_lexer(&lx);
}

// Empty lines are skipped.
Test(lexer_layout, blank_lines_skipped) {
  lexer_t lx;
  setup_lexer(&lx, "a\n\n\nb");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A line with only a space is skipped and gives no indentation.
Test(lexer_layout, space_only_line_skipped) {
  lexer_t lx;
  setup_lexer(&lx, "a\n \nb");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A comment-only line is skipped.
Test(lexer_layout, comment_only_line_skipped) {
  lexer_t lx;
  setup_lexer(&lx, "a\n// c\nb");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Two indent levels closed by two dedents at once.
Test(lexer_layout, two_indents_two_dedents) {
  lexer_t lx;
  setup_lexer(&lx, "a\n  b\n    c\nd");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "c");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  expect_tok(&lx, T_DEDENT);
  expect_text(&lx, T_ID, "d");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Dedent to the middle level, the last dedent comes at the end of input.
Test(lexer_layout, dedent_to_middle_level_then_dedent_at_eof) {
  lexer_t lx;
  setup_lexer(&lx, "a\n  b\n    c\n  d");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "c");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  expect_text(&lx, T_ID, "d");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  finish_lexer(&lx);
}

// A one-space indent is opened twice, with a dedent in between.
Test(lexer_layout, one_space_indent_twice) {
  lexer_t lx;
  setup_lexer(&lx, "a\n b\nc\n d");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  expect_text(&lx, T_ID, "c");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "d");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  finish_lexer(&lx);
}

// An open block is closed by a dedent at the end of input.
Test(lexer_layout, indent_then_dedent_at_eof) {
  lexer_t lx;
  setup_lexer(&lx, "a\n b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  finish_lexer(&lx);
}

// An if/then/else with indented blocks.
Test(lexer_layout, if_then_else_blocks) {
  lexer_t lx;
  setup_lexer(&lx, "if x then\n a\nelse\n b");
  expect_tok(&lx, T_KW_IF);
  expect_text(&lx, T_ID, "x");
  expect_tok(&lx, T_KW_THEN);
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  expect_tok(&lx, T_KW_ELSE);
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  finish_lexer(&lx);
}

// A tab between tokens is just whitespace.
Test(lexer_layout, tab_between_tokens) {
  lexer_t lx;
  setup_lexer(&lx, "a\tb");
  expect_text(&lx, T_ID, "a");
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A line with only a tab is skipped.
Test(lexer_layout, tab_only_line_skipped) {
  lexer_t lx;
  setup_lexer(&lx, "a\n\t\nb");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A newline after a closing bracket still ends the line.
Test(lexer_layout, call_then_newline_then_identifier) {
  lexer_t lx;
  setup_lexer(&lx, "f(a)\nb");
  expect_text(&lx, T_ID, "f");
  expect_tok(&lx, T_LPAREN);
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A newline inside brackets is ignored.
Test(lexer_layout, newline_inside_list_brackets) {
  lexer_t lx;
  setup_lexer(&lx, "[1,\n  2]");
  expect_tok(&lx, T_LBRACKET);
  expect_int(&lx, 1);
  expect_tok(&lx, T_COMMA);
  expect_int(&lx, 2);
  expect_tok(&lx, T_RBRACKET);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Newlines inside nested parentheses are ignored.
Test(lexer_layout, newlines_inside_nested_parens) {
  lexer_t lx;
  setup_lexer(&lx, "f(g(a,\n  b),\n  c)");
  expect_text(&lx, T_ID, "f");
  expect_tok(&lx, T_LPAREN);
  expect_text(&lx, T_ID, "g");
  expect_tok(&lx, T_LPAREN);
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_COMMA);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_COMMA);
  expect_text(&lx, T_ID, "c");
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// CRLF line endings work like LF.
Test(lexer_layout, crlf_line_ending) {
  lexer_t lx;
  setup_lexer(&lx, "a\r\nb");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A block comment at the start of a line does not change the indentation.
Test(lexer_layout, block_comment_at_line_start_no_indent) {
  lexer_t lx;
  setup_lexer(&lx, "a\n/* c */ b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Spaces before a block comment count as indentation of the line.
Test(lexer_layout, space_then_block_comment_indents) {
  lexer_t lx;
  setup_lexer(&lx, "a\n /* c */ b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  finish_lexer(&lx);
}

// A block closed by a dedent in the middle of the input.
Test(lexer_layout, indent_dedent_then_identifier) {
  lexer_t lx;
  setup_lexer(&lx, "a\n b\nc");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  expect_text(&lx, T_ID, "c");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Indentation inside brackets does not create INDENT.
Test(lexer_layout, indented_line_inside_parens_no_indent) {
  lexer_t lx;
  setup_lexer(&lx, "f(a,\n b)");
  expect_text(&lx, T_ID, "f");
  expect_tok(&lx, T_LPAREN);
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_COMMA);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

/* ------------------------------------------------------------------ */
/* Operators and other characters                                     */
/* ------------------------------------------------------------------ */

// All single-character operators and punctuation.
Test(lexer_operators, single_char_operators) {
  lexer_t lx;
  setup_lexer(&lx, "+ - * / = < > ( ) [ ] , ; : .");
  expect_tok(&lx, T_PLUS);
  expect_tok(&lx, T_MINUS);
  expect_tok(&lx, T_MUL);
  expect_tok(&lx, T_DIV);
  expect_tok(&lx, T_ASSIGN);
  expect_tok(&lx, T_LT);
  expect_tok(&lx, T_GT);
  expect_tok(&lx, T_LPAREN);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_LBRACKET);
  expect_tok(&lx, T_RBRACKET);
  expect_tok(&lx, T_COMMA);
  expect_tok(&lx, T_SEMICOLON);
  expect_tok(&lx, T_COLON);
  expect_tok(&lx, T_DOT);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// All two-character comparison operators.
Test(lexer_operators, comparison_operators) {
  lexer_t lx;
  setup_lexer(&lx, "== != <= >=");
  expect_tok(&lx, T_EQ);
  expect_tok(&lx, T_NEQ);
  expect_tok(&lx, T_LTE);
  expect_tok(&lx, T_GTE);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Comparison operators between identifiers without spaces.
Test(lexer_operators, equality_without_spaces) {
  lexer_t lx;
  setup_lexer(&lx, "a==b a!=b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_EQ);
  expect_text(&lx, T_ID, "b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_NEQ);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The longest operator is taken first, the rest is an assignment.
Test(lexer_operators, longest_match_with_extra_assign) {
  lexer_t lx;
  setup_lexer(&lx, "<== === !==");
  expect_tok(&lx, T_LTE);
  expect_tok(&lx, T_ASSIGN);
  expect_tok(&lx, T_EQ);
  expect_tok(&lx, T_ASSIGN);
  expect_tok(&lx, T_NEQ);
  expect_tok(&lx, T_ASSIGN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Plus followed by minus gives two tokens.
Test(lexer_operators, plus_then_minus) {
  lexer_t lx;
  setup_lexer(&lx, "a+-b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_PLUS);
  expect_tok(&lx, T_MINUS);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Empty parentheses.
Test(lexer_operators, empty_parens) {
  lexer_t lx;
  setup_lexer(&lx, "()");
  expect_tok(&lx, T_LPAREN);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A semicolon between identifiers.
Test(lexer_operators, semicolon_between_identifiers) {
  lexer_t lx;
  setup_lexer(&lx, "a;b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_SEMICOLON);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The @main token.
Test(lexer_operators, at_main) {
  lexer_t lx;
  setup_lexer(&lx, "@main");
  expect_tok(&lx, T_AT_MAIN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// An import with a wildcard.
Test(lexer_operators, import_wildcard) {
  lexer_t lx;
  setup_lexer(&lx, "import ifj26.*");
  expect_tok(&lx, T_KW_IMPORT);
  expect_text(&lx, T_ID, "ifj26");
  expect_tok(&lx, T_DOT);
  expect_tok(&lx, T_MUL);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A typed value declaration.
Test(lexer_operators, val_declaration_with_type) {
  lexer_t lx;
  setup_lexer(&lx, "val x: Int = 5");
  expect_tok(&lx, T_KW_VAL);
  expect_text(&lx, T_ID, "x");
  expect_tok(&lx, T_COLON);
  expect_tok(&lx, T_KW_INT);
  expect_tok(&lx, T_ASSIGN);
  expect_int(&lx, 5);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Less-or-equal without spaces.
Test(lexer_operators, lte_without_spaces) {
  lexer_t lx;
  setup_lexer(&lx, "a<=b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_LTE);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The left arrow is a single token.
Test(lexer_operators, left_arrow_without_spaces) {
  lexer_t lx;
  setup_lexer(&lx, "x<-1");
  expect_text(&lx, T_ID, "x");
  expect_tok(&lx, T_LEFT_ARROW);
  expect_int(&lx, 1);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

/* ------------------------------------------------------------------ */
/* Extensions                                                         */
/* ------------------------------------------------------------------ */

// Logical operators NOT, AND and OR.
Test(lexer_extensions, not_and_or_operators) {
  lexer_t lx;
  setup_lexer(&lx, "!a && b || !c");
  expect_tok(&lx, T_NOT);
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_AND);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_OR);
  expect_tok(&lx, T_NOT);
  expect_text(&lx, T_ID, "c");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// AND between boolean literals.
Test(lexer_extensions, true_and_false) {
  lexer_t lx;
  setup_lexer(&lx, "true && false");
  expect_tok(&lx, T_KW_TRUE);
  expect_tok(&lx, T_AND);
  expect_tok(&lx, T_KW_FALSE);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Chained method calls on an identifier.
Test(lexer_extensions, chained_member_access) {
  lexer_t lx;
  setup_lexer(&lx, "x.floor.toInt");
  expect_text(&lx, T_ID, "x");
  expect_tok(&lx, T_DOT);
  expect_text(&lx, T_ID, "floor");
  expect_tok(&lx, T_DOT);
  expect_text(&lx, T_ID, "toInt");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A method call on a string literal.
Test(lexer_extensions, string_dot_length) {
  lexer_t lx;
  setup_lexer(&lx, "\"abc\".length");
  expect_text(&lx, T_STRING_LIT, "abc");
  expect_tok(&lx, T_DOT);
  expect_text(&lx, T_ID, "length");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A method call on a double literal.
Test(lexer_extensions, double_dot_floor) {
  lexer_t lx;
  setup_lexer(&lx, "1.5.floor");
  expect_dbl(&lx, 1.5);
  expect_tok(&lx, T_DOT);
  expect_text(&lx, T_ID, "floor");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A for header: "to" and "by" are identifiers.
Test(lexer_extensions, for_header_with_to_and_by) {
  lexer_t lx;
  setup_lexer(&lx, "for i <- 1 to 10 by 2 do");
  expect_tok(&lx, T_KW_FOR);
  expect_text(&lx, T_ID, "i");
  expect_tok(&lx, T_LEFT_ARROW);
  expect_int(&lx, 1);
  expect_text(&lx, T_ID, "to");
  expect_int(&lx, 10);
  expect_text(&lx, T_ID, "by");
  expect_int(&lx, 2);
  expect_tok(&lx, T_KW_DO);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// "to" can be used as a variable name.
Test(lexer_extensions, val_named_to) {
  lexer_t lx;
  setup_lexer(&lx, "val to = 1");
  expect_tok(&lx, T_KW_VAL);
  expect_text(&lx, T_ID, "to");
  expect_tok(&lx, T_ASSIGN);
  expect_int(&lx, 1);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A multi-line for header with a guard and an indented block.
Test(lexer_extensions, multiline_for_with_guard) {
  lexer_t lx;
  setup_lexer(&lx, "for\n i <- 0 until n\n if i != 3\ndo\n print(i)");
  expect_tok(&lx, T_KW_FOR);
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "i");
  expect_tok(&lx, T_LEFT_ARROW);
  expect_int(&lx, 0);
  expect_text(&lx, T_ID, "until");
  expect_text(&lx, T_ID, "n");
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_KW_IF);
  expect_text(&lx, T_ID, "i");
  expect_tok(&lx, T_NEQ);
  expect_int(&lx, 3);
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  expect_tok(&lx, T_KW_DO);
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_INDENT);
  expect_text(&lx, T_ID, "print");
  expect_tok(&lx, T_LPAREN);
  expect_text(&lx, T_ID, "i");
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  expect_tok(&lx, T_DEDENT);
  finish_lexer(&lx);
}

// A list constructor call.
Test(lexer_extensions, list_constructor_call) {
  lexer_t lx;
  setup_lexer(&lx, "List(1, 2)");
  expect_tok(&lx, T_KW_LIST);
  expect_tok(&lx, T_LPAREN);
  expect_int(&lx, 1);
  expect_tok(&lx, T_COMMA);
  expect_int(&lx, 2);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A declaration of an empty list with a type.
Test(lexer_extensions, empty_list_declaration) {
  lexer_t lx;
  setup_lexer(&lx, "val e: List[Int] = List()");
  expect_tok(&lx, T_KW_VAL);
  expect_text(&lx, T_ID, "e");
  expect_tok(&lx, T_COLON);
  expect_tok(&lx, T_KW_LIST);
  expect_tok(&lx, T_LBRACKET);
  expect_tok(&lx, T_KW_INT);
  expect_tok(&lx, T_RBRACKET);
  expect_tok(&lx, T_ASSIGN);
  expect_tok(&lx, T_KW_LIST);
  expect_tok(&lx, T_LPAREN);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The concatenation operator with and without spaces.
Test(lexer_extensions, plus_plus_with_and_without_spaces) {
  lexer_t lx;
  setup_lexer(&lx, "a ++ b a++b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_PLUS_PLUS);
  expect_text(&lx, T_ID, "b");
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_PLUS_PLUS);
  expect_text(&lx, T_ID, "b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A static call on the List keyword.
Test(lexer_extensions, list_dot_range_call) {
  lexer_t lx;
  setup_lexer(&lx, "List.range(1, 10)");
  expect_tok(&lx, T_KW_LIST);
  expect_tok(&lx, T_DOT);
  expect_text(&lx, T_ID, "range");
  expect_tok(&lx, T_LPAREN);
  expect_int(&lx, 1);
  expect_tok(&lx, T_COMMA);
  expect_int(&lx, 10);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A range in parentheses followed by a method call.
Test(lexer_extensions, range_in_parens_to_list) {
  lexer_t lx;
  setup_lexer(&lx, "(1 to 5).toList");
  expect_tok(&lx, T_LPAREN);
  expect_int(&lx, 1);
  expect_text(&lx, T_ID, "to");
  expect_int(&lx, 5);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_DOT);
  expect_text(&lx, T_ID, "toList");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A nested function call with two arguments.
Test(lexer_extensions, nested_call_f_g_1_2) {
  lexer_t lx;
  setup_lexer(&lx, "f(g(1), 2)");
  expect_text(&lx, T_ID, "f");
  expect_tok(&lx, T_LPAREN);
  expect_text(&lx, T_ID, "g");
  expect_tok(&lx, T_LPAREN);
  expect_int(&lx, 1);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_COMMA);
  expect_int(&lx, 2);
  expect_tok(&lx, T_RPAREN);
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// An if-then-else expression assigned to a value.
Test(lexer_extensions, val_assigned_if_then_else_expression) {
  lexer_t lx;
  setup_lexer(&lx, "val a = if x < 0 then 0 - x else x");
  expect_tok(&lx, T_KW_VAL);
  expect_text(&lx, T_ID, "a");
  expect_tok(&lx, T_ASSIGN);
  expect_tok(&lx, T_KW_IF);
  expect_text(&lx, T_ID, "x");
  expect_tok(&lx, T_LT);
  expect_int(&lx, 0);
  expect_tok(&lx, T_KW_THEN);
  expect_int(&lx, 0);
  expect_tok(&lx, T_MINUS);
  expect_text(&lx, T_ID, "x");
  expect_tok(&lx, T_KW_ELSE);
  expect_text(&lx, T_ID, "x");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

/* ------------------------------------------------------------------ */
/* Interpolated strings                                               */
/* ------------------------------------------------------------------ */

// An interpolated string with a simple variable.
Test(lexer_interpolated, istr_dollar_variable) {
  lexer_t lx;
  setup_lexer(&lx, "s\"a$x\"");
  expect_text(&lx, T_INTERP_STRING, "a$x");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// An interpolated string with an expression in braces.
Test(lexer_interpolated, istr_braced_expression) {
  lexer_t lx;
  setup_lexer(&lx, "s\"Hello ${name}!\"");
  expect_text(&lx, T_INTERP_STRING, "Hello ${name}!");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A string literal inside ${...} is part of the expression text.
Test(lexer_interpolated, istr_string_inside_expression) {
  lexer_t lx;
  setup_lexer(&lx, "s\"${f(\"a\")}\"");
  expect_text(&lx, T_INTERP_STRING, "${f(\"a\")}");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A member of a string literal inside ${...}.
Test(lexer_interpolated, istr_string_member_inside_expression) {
  lexer_t lx;
  setup_lexer(&lx, "s\"${\"abc\".length}\"");
  expect_text(&lx, T_INTERP_STRING, "${\"abc\".length}");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A '}' inside a nested string does not end the expression.
Test(lexer_interpolated, istr_brace_inside_nested_string) {
  lexer_t lx;
  setup_lexer(&lx, "s\"a${f(\"}\")}b\"");
  expect_text(&lx, T_INTERP_STRING, "a${f(\"}\")}b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// Text after an expression with two nested strings.
Test(lexer_interpolated, istr_text_after_expression_with_strings) {
  lexer_t lx;
  setup_lexer(&lx, "s\"${f(\"a\", \"b\")} placem\"");
  expect_text(&lx, T_INTERP_STRING, "${f(\"a\", \"b\")} placem");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// "$$" before a brace is not an expression.
Test(lexer_interpolated, istr_dollar_dollar_before_brace) {
  lexer_t lx;
  setup_lexer(&lx, "s\"$${x}\"");
  expect_text(&lx, T_INTERP_STRING, "$${x}");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A string literal inside ${...} in a multi-line interpolated string.
Test(lexer_interpolated, istr_multiline_string_inside_expression) {
  lexer_t lx;
  setup_lexer(&lx, "s\"\"\"a${f(\"x\")}b\"\"\"");
  expect_text(&lx, T_INTERP_STRING, "a${f(\"x\")}b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// "$" followed by an ID that starts with '_'.
Test(lexer_interpolated, istr_dollar_underscore_identifier) {
  lexer_t lx;
  setup_lexer(&lx, "s\"$_x and $a1\"");
  expect_text(&lx, T_INTERP_STRING, "$_x and $a1");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

Test(lexer_interpolated, istr_identifier_before_quote) {
  lexer_t lx;
  setup_lexer(&lx, "s\"hi $name\"");
  expect_text(&lx, T_INTERP_STRING, "hi $name");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// An empty interpolated string.
Test(lexer_interpolated, istr_empty) {
  lexer_t lx;
  setup_lexer(&lx, "s\"\"");
  expect_text(&lx, T_INTERP_STRING, "");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A multi-line interpolated string keeps the newline.
Test(lexer_interpolated, istr_multiline_with_newline) {
  lexer_t lx;
  setup_lexer(&lx, "s\"\"\"a$x\nb\"\"\"");
  expect_text(&lx, T_INTERP_STRING, "a$x\nb");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The escape sequence \n in an interpolated string becomes a newline.
Test(lexer_interpolated, istr_escaped_newline) {
  lexer_t lx;
  setup_lexer(&lx, "s\"a\\nb\"");
  expect_text(&lx, T_INTERP_STRING, "a\nb");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// The escaped quote in an interpolated string becomes a quote.
Test(lexer_interpolated, istr_escaped_quote) {
  lexer_t lx;
  setup_lexer(&lx, "s\"a\\\"b\"");
  expect_text(&lx, T_INTERP_STRING, "a\"b");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

// A space between s and the quote makes an identifier and a normal string.
Test(lexer_interpolated, s_space_string_is_id_and_str) {
  lexer_t lx;
  setup_lexer(&lx, "s \"a\"");
  expect_text(&lx, T_ID, "s");
  expect_text(&lx, T_STRING_LIT, "a");
  expect_tok(&lx, T_EOL);
  finish_lexer(&lx);
}

/* ------------------------------------------------------------------ */
/* Lexical errors (all must exit with ERR_LEX)                        */
/* ------------------------------------------------------------------ */

Test(lexer_errors, leading_zeros_00, .exit_code = ERR_LEX) { lex_error("00"); }

Test(lexer_errors, leading_zeros_012, .exit_code = ERR_LEX) { lex_error("012"); }

Test(lexer_errors, exponent_without_digits_1e, .exit_code = ERR_LEX) { lex_error("1e"); }

Test(lexer_errors, exponent_sign_without_digits_1e_plus, .exit_code = ERR_LEX) { lex_error("1e+"); }

Test(lexer_errors, underscore_then_letter_1_a, .exit_code = ERR_LEX) { lex_error("1_a"); }

Test(lexer_errors, newline_in_single_line_string, .exit_code = ERR_LEX) { lex_error("\"a\nb\""); }

Test(lexer_errors, unknown_escape_q, .exit_code = ERR_LEX) { lex_error("\"\\q\""); }

Test(lexer_errors, backslash_at_end_of_string, .exit_code = ERR_LEX) { lex_error("\"abc\\"); }

Test(lexer_errors, unterminated_block_comment, .exit_code = ERR_LEX) { lex_error("/* abc"); }

Test(lexer_errors, unterminated_nested_block_comment, .exit_code = ERR_LEX) { lex_error("/* a /* b */"); }

Test(lexer_errors, lone_backslash, .exit_code = ERR_LEX) { lex_error("\\"); }

Test(lexer_errors, lone_ampersand, .exit_code = ERR_LEX) { lex_error("&"); }

Test(lexer_errors, lone_pipe, .exit_code = ERR_LEX) { lex_error("|"); }

Test(lexer_errors, backtick_character, .exit_code = ERR_LEX) { lex_error("`"); }

Test(lexer_errors, left_brace_character, .exit_code = ERR_LEX) { lex_error("{"); }

Test(lexer_errors, right_brace_character, .exit_code = ERR_LEX) { lex_error("}"); }

Test(lexer_errors, percent_character, .exit_code = ERR_LEX) { lex_error("%"); }

Test(lexer_errors, hash_character, .exit_code = ERR_LEX) { lex_error("#"); }

Test(lexer_errors, lone_at_sign, .exit_code = ERR_LEX) { lex_error("@"); }

Test(lexer_errors, at_space_main, .exit_code = ERR_LEX) { lex_error("@ main"); }

Test(lexer_errors, tab_indent_before_identifier, .exit_code = ERR_LEX) { lex_error("\ta"); }

Test(lexer_errors, tab_before_comment_then_identifier, .exit_code = ERR_LEX) { lex_error("a\n\t/* c */ b"); }

Test(lexer_errors, token_after_multiline_block_comment, .exit_code = ERR_LEX) { lex_error("a /* x\ny */ b"); }

Test(lexer_errors, int_followed_by_letters, .exit_code = ERR_LEX) { lex_error("12abc"); }

Test(lexer_errors, hex_literal, .exit_code = ERR_LEX) { lex_error("0x1F"); }

Test(lexer_errors, long_suffix, .exit_code = ERR_LEX) { lex_error("10L"); }

Test(lexer_errors, float_suffix_f, .exit_code = ERR_LEX) { lex_error("1.5f"); }

Test(lexer_errors, d_suffix_on_int, .exit_code = ERR_LEX) { lex_error("1d"); }

Test(lexer_errors, unterminated_string_abc, .exit_code = ERR_LEX) { lex_error("\"abc"); }

Test(lexer_errors, lone_double_quote, .exit_code = ERR_LEX) { lex_error("\""); }

Test(lexer_errors, multiline_string_one_closing_quote, .exit_code = ERR_LEX) { lex_error("\"\"\"a\""); }

Test(lexer_errors, leading_zeros_01, .exit_code = ERR_LEX) { lex_error("01"); }

Test(lexer_errors, leading_zeros_00_underscore_1, .exit_code = ERR_LEX) { lex_error("00_1"); }

Test(lexer_errors, zero_underscore_letter, .exit_code = ERR_LEX) { lex_error("0_a"); }

Test(lexer_errors, leading_zeros_then_dot_007, .exit_code = ERR_LEX) { lex_error("007."); }

Test(lexer_errors, fraction_underscore_letter, .exit_code = ERR_LEX) { lex_error("1.5_a"); }

Test(lexer_errors, trailing_underscore_in_int, .exit_code = ERR_LEX) { lex_error("1_"); }

Test(lexer_errors, at_unknown_name_x, .exit_code = ERR_LEX) { lex_error("@x"); }

Test(lexer_errors, at_long_unknown_name, .exit_code = ERR_LEX) { lex_error("@aaaaaaaaaaaaaaaaaaaaaaaa"); }

Test(lexer_errors, multiline_comment_then_slash_identifier, .exit_code = ERR_LEX) { lex_error("a /* x\ny */ /b"); }

Test(lexer_errors, tab_indent_after_line, .exit_code = ERR_LEX) { lex_error("a\n\tb"); }

Test(lexer_errors, dedent_to_unknown_level, .exit_code = ERR_LEX) { lex_error("a\n    b\n  c"); }

Test(lexer_errors, dollar_character, .exit_code = ERR_LEX) { lex_error("$"); }

Test(lexer_errors, unterminated_interpolated_string, .exit_code = ERR_LEX) { lex_error("s\"abc"); }

Test(lexer_errors, newline_in_single_line_interpolated_string, .exit_code = ERR_LEX) { lex_error("s\"a\nb\""); }

Test(lexer_errors, interpolated_multiline_one_closing_quote, .exit_code = ERR_LEX) { lex_error("s\"\"\"a\""); }

Test(lexer_errors, exponent_underscore_letter, .exit_code = ERR_LEX) { lex_error("1e1_a"); }

Test(lexer_errors, unterminated_multiline_string_abc, .exit_code = ERR_LEX) { lex_error("\"\"\"abc"); }

Test(lexer_errors, multiline_string_two_closing_quotes, .exit_code = ERR_LEX) { lex_error("\"\"\"a\"\""); }
// AI-END 1

Test(lexer_errors, bracket_continuation_same_indent, .exit_code = ERR_LEX) { lex_error("a =\n  f(1,\n  2)"); }

Test(lexer_errors, bracket_continuation_less_indent, .exit_code = ERR_LEX) { lex_error("a =\n  f(1,\n2)"); }

Test(lexer_errors, bracket_continuation_not_indented, .exit_code = ERR_LEX) { lex_error("f(1,\n2)"); }

Test(lexer_errors, bracket_continuation_tab, .exit_code = ERR_LEX) { lex_error("f(1,\n\t2)"); }

Test(lexer_errors, bracket_continuation_tab_after_spaces, .exit_code = ERR_LEX) { lex_error("a =\n  f(1,\n\t  2)"); }

Test(lexer_errors, interpolated_unterminated_expression, .exit_code = ERR_LEX) { lex_error("s\"${f(\"a\")"); }

Test(lexer_errors, interpolated_unterminated_nested_string, .exit_code = ERR_LEX) { lex_error("s\"${f(\"a"); }

Test(lexer_errors, interpolated_newline_inside_expression, .exit_code = ERR_LEX) { lex_error("s\"${f(\n)}\""); }

Test(lexer_errors, interpolated_lone_dollar, .exit_code = ERR_LEX) { lex_error("s\"$\""); }

Test(lexer_errors, interpolated_dollar_at_end, .exit_code = ERR_LEX) { lex_error("s\"a$\""); }

Test(lexer_errors, interpolated_dollar_digit, .exit_code = ERR_LEX) { lex_error("s\"$1\""); }

Test(lexer_errors, interpolated_dollar_space, .exit_code = ERR_LEX) { lex_error("s\"cena $ x\""); }

Test(lexer_errors, interpolated_dollar_underscore, .exit_code = ERR_LEX) { lex_error("s\"$_\""); }

Test(lexer_errors, interpolated_dollar_in_multiline, .exit_code = ERR_LEX) { lex_error("s\"\"\"a $ b\"\"\""); }

/* ---------- newline_before ---------- */
// AI-BEGIN 2
// AI tool and model: <claude,sonnet5.5>
/* Prompt used: Mám lexer v C a potrebujem k nemu dopísať unit testy v Criterione do súboru
`tests/unit/test_lexer.c`.

Hlavičky `tokens.h`, `lexer.h` a `error.h` ti pošlem, ale `lexer.c` nie.

Ide o testovanie `newline_before`. Keď je newline vo vnútri zátvoriek `()` alebo `[]`, prvý token za ním má mať
`newline_before = true`. Všetky ostatné tokeny majú mať false, vrátane EOL a T_EOF.

Vstupy sú C string literály, čiže `\n` predstavuje nový riadok. Potrebujem samostatný test pre každý z týchto vstupov:

`"[1,\n2]"` – true má byť iba INT 2.

`"f(a,\n  b)"` – true má byť iba ID b.

`"f(\n)"` – true má byť iba RPAREN.

`"f(a,\n\n b)"` – true má byť iba ID b.

`"f(a,\n // c\n b)"` – true má byť iba ID b.

`"f(a)\nb"` – žiadny token nemá mať true.

V každom teste použi `tmpfile`, tokeny čítaj cez `get_next_token` až po T_EOF a pri každom skontroluj `newline_before`.
Texty ID tokenov uvoľni, na konci zavolaj `lexer_free`.

Všetky testy daj do skupiny `lexer_newline_before`. Názvy vymysli po anglicky v snake_case a nad každý test daj krátky
komentár. Používaj obyčajné `cr_assert`.

Pošli mi celý obsah súboru `tests/unit/test_lexer.c`, nič navyše. Nepridávaj žiadne ďalšie prípady a nemeň vstupy
ani očakávané výsledky.
*/
// Lexes the text up to T_EOF and checks newline_before of every token (T_EOF included) against expected.
// Frees the text of T_ID tokens and the lexer.
static void check_newline_before(const char* text, const bool* expected, size_t count) {
  FILE* in = tmpfile();
  cr_assert(in != NULL, "tmpfile failed");
  fputs(text, in);
  rewind(in);

  lexer_t lx;
  lexer_init(&lx, in);

  size_t i = 0;
  token_t t;
  do {
    t = get_next_token(&lx);
    cr_assert(i < count, "more tokens than expected");
    cr_assert(t.newline_before == expected[i], "token %zu: expected newline_before=%d, got %d", i, expected[i],
              t.newline_before);
    if (t.type == T_ID) {
      free(t.value.string_value);
    }
    i++;
  } while (t.type != T_EOF);
  cr_assert(i == count, "expected %zu tokens, got %zu", count, i);

  lexer_free(&lx);
  fclose(in);
}

// Newline inside brackets: only INT 2 has newline_before.
Test(lexer_newline_before, bracket_list_marks_second_int) {
  // LBRACKET, INT 1, COMMA, INT 2, RBRACKET, EOL, EOF
  const bool expected[] = {false, false, false, true, false, false, false};
  check_newline_before("[1,\n  2]", expected, sizeof(expected) / sizeof(expected[0]));
}

// Newline and indentation inside parentheses: only ID b has newline_before.
Test(lexer_newline_before, paren_args_marks_second_arg) {
  // ID f, LPAREN, ID a, COMMA, ID b, RPAREN, EOL, EOF
  const bool expected[] = {false, false, false, false, true, false, false, false};
  check_newline_before("f(a,\n b)", expected, sizeof(expected) / sizeof(expected[0]));
}

// Newline right after the opening parenthesis: only RPAREN has newline_before.
Test(lexer_newline_before, empty_call_marks_rparen) {
  // ID f, LPAREN, RPAREN, EOL, EOF
  const bool expected[] = {false, false, true, false, false};
  check_newline_before("f(\n)", expected, sizeof(expected) / sizeof(expected[0]));
}

// An empty line inside parentheses: only ID b has newline_before.
Test(lexer_newline_before, blank_line_in_parens_marks_next_token) {
  // ID f, LPAREN, ID a, COMMA, ID b, RPAREN, EOL, EOF
  const bool expected[] = {false, false, false, false, true, false, false, false};
  check_newline_before("f(a,\n\n b)", expected, sizeof(expected) / sizeof(expected[0]));
}

// A comment line inside parentheses: only ID b has newline_before.
Test(lexer_newline_before, comment_line_in_parens_marks_next_token) {
  // ID f, LPAREN, ID a, COMMA, ID b, RPAREN, EOL, EOF
  const bool expected[] = {false, false, false, false, true, false, false, false};
  check_newline_before("f(a,\n // c\n b)", expected, sizeof(expected) / sizeof(expected[0]));
}

// A newline after the closing parenthesis is a normal EOL: no token has newline_before.
Test(lexer_newline_before, newline_after_parens_marks_nothing) {
  // ID f, LPAREN, ID a, RPAREN, EOL, ID b, EOL, EOF
  const bool expected[] = {false, false, false, false, false, false, false, false};
  check_newline_before("f(a)\nb", expected, sizeof(expected) / sizeof(expected[0]));
}
// AI-END 2
