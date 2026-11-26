# Syntax and semantic analysis

The analysis is split into three parts: LL grammar based structure parser, precedential analysis based expression parser, and semantic analyzer.

The parser fetches tokens from the lexer, and builds a tree of symbol tables. It also creates an internal representation of the source code in the form of an abstract syntax tree. After the LL and expression parser finishes parsing the source code, the semantic analyzer goes over the AST and symbol table tree. The semantic analyzer checks for semantic rule violations. After successful semantic analysis, the AST is passed to the code generator module.

## LL grammar

The following rules are implemented in `parser.c` using the recursive descent approach. Each non-terminal has a corresponding boolean function implemented. Each function returns `false` on syntax error, `true` otherwise. Whenever needed, nodes of the AST are built. When entering a block, a node in the tree of symbol tables is created. Each node in the symbol tables tree represents a scope.

The LL parser fetches tokens from the lexer. When it encounters the `<expression>` non-terminal in the rules, it passes the control over the parsing process to the expression parser. Tokens needed by the expression parser, that have already been read by the LL parser, are pushed onto a stack of tokens, which is passed to the expression parser. A boolean predicate callback function is also passed to the expression parser. The result of the predicate function tells the expression parser whether the current token is a valid expression ending token based on the current LL rule. When the expression parser successfully finishes parsing an expression, it returns an AST subtree along with a stack of already read tokens from the lexer, which are needed for the LL parser rules.

1. `<program>` → `<import>` `<functions>` `T_EOF`
2. `<functions>` → `<function>` `<after function>`
3. `<function>` → `<main>`
4. `<function>` → `T_KW_DEF` `T_ID` `T_LPAREN` `<fn params>` `T_RPAREN` `<optional data type>` `T_ASSIGN` `<after function definition>`
5. `<after function definition>` → `T_EOL` `<block>`
6. `<after function definition>` → `<expression>` `T_EOL`
7. `<after function>` → ε
8. `<after function>` → `<functions>`
9. `<import>` → `T_KW_IMPORT` `T_ID="ifj26"` `T_DOT` `T_MUL` `T_EOL`
10. `<main>` → `T_AT_MAIN` `<optional eol>` `T_KW_DEF` `T_ID` `T_LPAREN` `<fn params>` `T_RPAREN` `<optional data type>` `T_ASSIGN` `<after function definition>`
11. `<optional eol>` → ε
12. `<optional eol>` → `T_EOL`

<!-- Numbers missing because I did changes to the grammar and did not want to renumber all the rules here and in the code. -->

15. `<optional data type>` → ε
16. `<optional data type>` → `T_COLON` `<data type>`
17. `<fn params>` → ε
18. `<fn params>` → `<fn param>`
19. `<fn param>` → `T_ID` `T_COLON` `<data type>` `<fn param separator>`
20. `<fn param separator>` → ε
21. `<fn param separator>` → `T_COMMA` `<after comma fn param>`
22. `<after comma fn param>` → `<fn param>`
23. `<after comma fn param>` → ε\
    When the current token is `T_RPAREN` and `newline_before == true`.
24. `<data type>` → `T_KW_INT`
25. `<data type>` → `T_KW_DOUBLE`
26. `<data type>` → `T_KW_STRING`
27. `<data type>` → `T_KW_UNIT`
28. `<data type>` → `T_KW_BOOLEAN`
29. `<data type>` → `T_KW_LIST` `T_LBRACKET` `<data type>` `T_RBRACKET`
30. `<block>` → `T_INDENT` `<statements>` `T_DEDENT`
31. `<statements>` → `<line in block>` `<after statement line>`
32. `<statements>` → `<control statement line>` `<after statement line>`
33. `<statement line>` → `<statement>` `<after statement semicolon>`
34. `<after statement semicolon>` → ε
35. `<after statement semicolon>` → `T_SEMICOLON` `<statement line>`
36. `<statement or control line>` → `<line in block>`
37. `<statement or control line>` → `<control statement line>`
38. `<control statement line>` → `<control statement>`
39. `<line in block>` → `<statement>` `<after statement in block>`
40. `<after statement in block>` → `T_EOL`
41. `<after statement in block>` → `T_SEMICOLON` `<statement or control line>`
42. `<statement>` → `T_KW_RETURN` `<return expression>`
43. `<return expression>` → ε
44. `<return expression>` → `<expression>`
45. `<statement>` → `<expression>`\
    When the current token is one of `T_INT_LIT`, `T_DOUBLE_LIT`, `T_STRING_LIT`, `T_LPAREN`, `T_KW_TRUE`, `T_KW_FALSE`, `T_KW_LIST`, or `T_INTERP_STRING`. If `is_at_line_start == false`, `T_PLUS`, `T_MINUS`, and `T_NOT` are also allowed.
46. `<statement>` → `T_ID` `<after statement id>`
47. `<after statement id>` → `<expression>`\
    When the current token is one of `T_PLUS`, `T_MINUS`, `T_MUL`, `T_DIV`, `T_EQ`, `T_NEQ`, `T_LT`, `T_LTE`, `T_GT`, `T_GTE`, `T_AND`, `T_OR`, `T_DOT`, or `T_PLUS_PLUS`. Pass expression parser the leading `T_ID`.
48. `<after statement id>` → `<fn call>`\
    When the current token is `T_LPAREN`, pass the leading `T_ID` and the opening parenthesis to the expression parser. This may also be indexing, the expression parser can recognize that.
49. `<after statement id>` → `<assign existing>`\
    Pass only the expression after `T_ASSIGN` to the expression parser.
50. `<after statement id>` → ε `<expression>`\
    When the current token is `T_EOL`, `T_SEMICOLON`, or `T_KW_ELSE`, pass the previously read `T_ID` to the expression parser.
51. `<after statement line>` → ε\
    When the current token is `T_DEDENT`.
52. `<after statement line>` → `<statements>`
53. `<fn call>` → `<expression>`\
    Pass the previously read `T_ID` and the opening `T_LPAREN` to the expression parser.
54. `<statement>` → `T_KW_VAR` `T_ID` `<optional data type>` `T_ASSIGN` `<expression>`
55. `<statement>` → `T_KW_VAL` `T_ID` `<optional data type>` `T_ASSIGN` `<expression>`
56. `<assign existing>` → `T_ASSIGN` `<expression>`
57. `<control statement>` → `T_KW_WHILE` `<expression>` `T_KW_DO` `T_EOL` `<block>`
58. `<control statement>` → `T_KW_IF` `<expression>` `T_KW_THEN` `<if then>` `<else>`
59. `<if then>` → `T_EOL` `<block>`
60. `<if then>` → `<statement line>` `<after if inline>`
61. `<after if inline>` → ε\
    When the current token is `T_KW_ELSE`.
62. `<after if inline>` → `T_EOL`
63. `<else>` → ε
64. `<else>` → `T_KW_ELSE` `<after else>`
65. `<after else>` → `T_EOL` `<block>`
66. `<after else>` → `<statement line>` `T_EOL`
67. `<after else>` → `T_KW_IF` `<expression>` `T_KW_THEN` `<if then>` `<else>`
68. `<control statement>` → `T_KW_FOR` `<for header>`
69. `<for header>` → `T_ID` `T_LEFT_ARROW` `<expression>` `<for limit>` `T_KW_DO` `<after for do>`
70. `<for header>` → `T_EOL` `T_INDENT` `T_ID` `T_LEFT_ARROW` `<expression>` `<for limit>` `T_EOL` `<for guard>` `T_DEDENT` `T_KW_DO` `<after for do>`
71. `<for limit>` → `T_ID="to"` `<expression>` `<for step>`
72. `<for limit>` → `T_ID="until"` `<expression>`
73. `<for limit>` → ε
74. `<for step>` → ε
75. `<for step>` → `T_ID="by"` `<expression>`
76. `<after for do>` → `T_EOL` `<block>`
77. `<after for do>` → `<line in block>`
78. `<for guard>` → ε
79. `<for guard>` → `T_KW_IF` `<expression>` `T_EOL` `<for guard>`

## LL table

The same conditions mentioned in the rules above apply in the LL table.

```{=latex}
\begingroup
\setlength{\LTpre}{4pt}
\setlength{\LTpost}{4pt}
```

|                                | `T_KW_IMPORT` | `T_AT_MAIN` | `T_KW_DEF` | `T_EOF` |
| ------------------------------ | ------------- | ----------- | ---------- | ------- |
| `<program>`                    | 1             |             |            |         |
| `<functions>`                  |               | 2           | 2          |         |
| `<function>`                   |               | 3           | 4          |         |
| `<after function>`             |               | 8           | 8          | 7       |
| `<import>`                     | 9             |             |            |         |
| `<main>`                       |               | 10          |            |         |
| `<optional eol>`               |               |             | 11         |         |

|                               | `T_ID`           | `T_COMMA` | `T_LPAREN` | `T_RPAREN` |
| ----------------------------- | ---------------- | --------- | ---------- | ---------- |
| `<after function definition>` | 6                |           | 6          |            |
| `<fn params>`                 | 18               |           |            | 17         |
| `<fn param>`                  | 19               |           |            |            |
| `<fn param separator>`        |                  | 21        |            | 20         |
| `<after comma fn param>`      | 22               |           |            | 23         |
| `<statements>`                | 31               |           | 31         |            |
| `<statement line>`            | 33               |           | 33         |            |
| `<statement or control line>` | 36               |           | 36         |            |
| `<line in block>`             | 39               |           | 39         |            |
| `<statement>`                 | 46               |           | 45         |            |
| `<return expression>`         | 44               |           | 44         |            |
| `<after statement id>`        |                  |           | 48         |            |
| `<after statement line>`      | 52               |           | 52         |            |
| `<fn call>`                   |                  |           | 53         |            |
| `<if then>`                   | 60               |           | 60         |            |
| `<else>`                      | 63               |           | 63         |            |
| `<after else>`                | 66               |           | 66         |            |
| `<for header>`                | 69               |           |            |            |
| `<for limit>`                 | 71[^ft], 72[^fu] |           |            |            |
| `<for step>`                  | 75[^fb]          |           |            |            |
| `<after for do>`              | 77               |           | 77         |            |

[^ft]: When the identifier is `to`.
[^fu]: When the identifier is `until`.
[^fb]: When the identifier is `by`.

|                                | `T_EOL` | `T_INDENT` | `T_DEDENT` | `T_SEMICOLON` |
| ------------------------------ | ------- | ---------- | ---------- | ------------- |
| `<after function definition>`  | 5       |            |            |               |
| `<optional eol>`               | 12      |            |            |               |
| `<block>`                      |         | 30         |            |               |
| `<after statement semicolon>`  | 34      |            |            | 35            |
| `<after statement in block>`   | 40      |            |            | 41            |
| `<return expression>`          | 43      |            |            | 43            |
| `<after statement id>`         | 50      |            |            | 50            |
| `<after statement line>`       |         |            | 51         |               |
| `<if then>`                    | 59      |            |            |               |
| `<after if inline>`            | 62      |            |            |               |
| `<else>`                       |         |            | 63         |               |
| `<after else>`                 | 65      |            |            |               |
| `<for header>`                 | 70      |            |            |               |
| `<for limit>`                  | 73      |            |            |               |
| `<for step>`                   | 74      |            |            |               |
| `<after for do>`               | 76      |            |            |               |
| `<for guard>`                  |         |            | 78         |               |

|                                | `T_ASSIGN` | `T_COLON` | `T_KW_INT` | `T_KW_DOUBLE` |
| ------------------------------ | ---------- | --------- | ---------- | ------------- |
| `<optional data type>`         | 15         | 16        |            |               |
| `<data type>`                  |            |           | 24         | 25            |
| `<after statement id>`         | 49         |           |            |               |
| `<assign existing>`            | 56         |           |            |               |

|                                | `T_KW_STRING` | `T_KW_UNIT` | `T_KW_BOOLEAN` | `T_KW_LIST` |
| ------------------------------ | ------------- | ----------- | -------------- | ----------- |
| `<after function definition>`  |               |             |                | 6           |
| `<data type>`                  | 26            | 27          | 28             | 29          |
| `<statements>`                 |               |             |                | 31          |
| `<statement line>`             |               |             |                | 33          |
| `<statement or control line>`  |               |             |                | 36          |
| `<line in block>`              |               |             |                | 39          |
| `<statement>`                  |               |             |                | 45          |
| `<return expression>`          |               |             |                | 44          |
| `<after statement line>`       |               |             |                | 52          |
| `<if then>`                    |               |             |                | 60          |
| `<else>`                       |               |             |                | 63          |
| `<after else>`                 |               |             |                | 66          |
| `<after for do>`               |               |             |                | 77          |

|                                | `T_INT_LIT` | `T_DOUBLE_LIT` | `T_STRING_LIT` |
| ------------------------------ | ----------- | -------------- | -------------- |
| `<after function definition>`  | 6           | 6              | 6              |
| `<statements>`                 | 31          | 31             | 31             |
| `<statement line>`             | 33          | 33             | 33             |
| `<statement or control line>`  | 36          | 36             | 36             |
| `<line in block>`              | 39          | 39             | 39             |
| `<statement>`                  | 45          | 45             | 45             |
| `<return expression>`          | 44          | 44             | 44             |
| `<after statement line>`       | 52          | 52             | 52             |
| `<if then>`                    | 60          | 60             | 60             |
| `<else>`                       | 63          | 63             | 63             |
| `<after else>`                 | 66          | 66             | 66             |
| `<after for do>`               | 77          | 77             | 77             |

|                                | `T_INTERP_STRING` |
| ------------------------------ | ----------------- |
| `<statements>`                 | 31                |
| `<statement line>`             | 33                |
| `<statement or control line>`  | 36                |
| `<line in block>`              | 39                |
| `<statement>`                  | 45                |
| `<after statement line>`       | 52                |
| `<if then>`                    | 60                |
| `<else>`                       | 63                |
| `<after else>`                 | 66                |
| `<after for do>`               | 77                |
| `<after function definition>`  | 6                 |
| `<return expression>`          | 44                |

|                                | `T_KW_TRUE` | `T_KW_FALSE` | `T_KW_VAR` | `T_KW_VAL` |
| ------------------------------ | ----------- | ------------ | ---------- | ---------- |
| `<after function definition>`  | 6           | 6            |            |            |
| `<statements>`                 | 31          | 31           | 31         | 31         |
| `<statement line>`             | 33          | 33           | 33         | 33         |
| `<statement or control line>`  | 36          | 36           | 36         | 36         |
| `<line in block>`              | 39          | 39           | 39         | 39         |
| `<statement>`                  | 45          | 45           | 54         | 55         |
| `<return expression>`          | 44          | 44           |            |            |
| `<after statement line>`       | 52          | 52           | 52         | 52         |
| `<if then>`                    | 60          | 60           | 60         | 60         |
| `<else>`                       | 63          | 63           | 63         | 63         |
| `<after else>`                 | 66          | 66           | 66         | 66         |
| `<after for do>`               | 77          | 77           | 77         | 77         |

|                                | `T_KW_IF` | `T_KW_ELSE` | `T_KW_WHILE` | `T_KW_FOR` |
| ------------------------------ | --------- | ----------- | ------------ | ---------- |
| `<after function definition>`  | 6         |             |              |            |
| `<statements>`                 | 32        |             | 32           | 32         |
| `<after statement semicolon>`  |           | 34          |              |            |
| `<statement or control line>`  | 37        |             | 37           | 37         |
| `<control statement line>`     | 38        |             | 38           | 38         |
| `<return expression>`          | 44        | 43          |              |            |
| `<after statement id>`         |           | 50          |              |            |
| `<after statement line>`       | 52        |             | 52           | 52         |
| `<control statement>`          | 58        |             | 57           | 68         |
| `<after if inline>`            |           | 61          |              |            |
| `<else>`                       | 63        | 64          | 63           | 63         |
| `<after else>`                 | 67        |             |              |            |
| `<for guard>`                  | 79        |             |              |            |

|                                | `T_KW_RETURN` | `T_KW_DO` | `T_PLUS`  | `T_MINUS` | `T_NOT` |
| ------------------------------ | ------------- | --------- | --------- | --------- | ------- |
| `<after function definition>`  |               |           |           | 6         | 6       |
| `<statements>`                 | 31            |           |           |           |         |
| `<statement line>`             | 33            |           | 33        | 33        | 33      |
| `<statement or control line>`  | 36            |           | 36        | 36        | 36      |
| `<line in block>`              | 39            |           | 39        | 39        | 39      |
| `<statement>`                  | 42            |           | 45        | 45        | 45      |
| `<return expression>`          |               |           |           | 44        | 44      |
| `<after statement id>`         |               |           | 47        | 47        |         |
| `<after statement line>`       | 52            |           |           |           |         |
| `<if then>`                    | 60            |           | 60        | 60        | 60      |
| `<else>`                       | 63            |           |           |           |         |
| `<after else>`                 | 66            |           | 66        | 66        | 66      |
| `<for limit>`                  |               | 73        |           |           |         |
| `<for step>`                   |               | 74        |           |           |         |
| `<after for do>`               | 77            |           | 77        | 77        | 77      |

|                                | `T_MUL` | `T_DIV` | `T_EQ` | `T_NEQ` | `T_LT` | `T_LTE` |
| ------------------------------ | ------- | ------- | ------ | ------- | ------ | ------- |
| `<after statement id>`         | 47      | 47      | 47     | 47      | 47     | 47      |

|                                | `T_PLUS_PLUS` | `T_GT` | `T_GTE` | `T_AND` | `T_OR` | `T_DOT` |
| ------------------------------ | ------------- | ------ | ------- | ------- | ------ | ------- |
| `<after statement id>`         | 47            | 47     | 47      | 47      | 47     | 47      |

```{=latex}
\endgroup
```

```{=latex}
\newpage
```

## Precedence analysis


```{=latex}
\begin{table}[htbp]
\centering
\small
\newlength{\pacell}\setlength{\pacell}{20pt}
\newcommand{\pc}[1]{\parbox[c][\pacell][c]{\pacell}{\centering #1}}
\newcommand{\pb}[1]{{\boldmath\bfseries #1}}
\newcommand{\ph}[1]{#1}
\setlength{\tabcolsep}{0pt}
\renewcommand{\arraystretch}{0}
\makebox[\textwidth][c]{%
\begin{tabular}{|c||c|c|c|c|c|c|c|c|c|c|c|c|c|c|c|c|c|c|c|c|c|c|c|}
\hline
\pc{} & \pc{\ph{$+$}} & \pc{\ph{$-$}} & \pc{\ph{$*$}} & \pc{\ph{$/$}} & \pc{\ph{$<$}} & \pc{\ph{$<=$}} & \pc{\ph{$>$}} & \pc{\ph{$>=$}} & \pc{\ph{$==$}} & \pc{\ph{!$=$}} & \pc{\ph{U$-$}} & \pc{\ph{$($}} & \pc{\ph{$)$}} & \pc{\ph{id}} & \pc{\ph{!}} & \pc{\ph{\&\&}} & \pc{\ph{$\vert\vert$}} & \pc{\ph{.}} & \pc{\ph{$+$\kern0pt$+$}} & \pc{\ph{to}} & \pc{\ph{\footnotesize until}} & \pc{\ph{by}} & \pc{\ph{\$}} \\
\hline\hline
\pc{\ph{$+$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$-$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$*$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$/$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$<$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} & \pc{} & \pc{} & \pc{} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$<=$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} & \pc{} & \pc{} & \pc{} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$>$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} & \pc{} & \pc{} & \pc{} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$>=$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} & \pc{} & \pc{} & \pc{} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$==$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} & \pc{} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{!$=$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} & \pc{} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{U$-$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$($}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{\pb{$=$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} \\ \hline
\pc{\ph{$)$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{} & \pc{} & \pc{\pb{$>$}} & \pc{} & \pc{} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{id}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{} & \pc{} & \pc{\pb{$>$}} & \pc{} & \pc{} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{!}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{\&\&}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$\vert\vert$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{.}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{} & \pc{\pb{$>$}} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{$+$\kern0pt$+$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{$<$} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{to}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} & \pc{} & \pc{\pb{$>$}} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{\footnotesize until}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} & \pc{} & \pc{} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{by}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{\pb{$>$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} & \pc{} & \pc{} & \pc{\pb{$>$}} \\ \hline
\pc{\ph{\$}} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{$<$} & \pc{} \\ \hline
\end{tabular}}
\caption{Precedence table}
\end{table}
```

The precedence table is constructed based on the default operators from the IFJ26 language, as defined in the IFJ26 language specification. Their priority and asociativity decides where the handle start marks (<), and the handle end marks(>) were placed. The table was then filled using rules for identificators (id), brackets, and the ending symbol($). The implementation of the expression parser is constructed based on this table and the use of reduction rules for nonterminals. These rules enable the simplification of whole expressions down to one nonterminal item. The analyser is successful when only one nonterminal is present on its stack and when the token received is the ending token confirmed by an LL parser callback function. The ending token is then pushed back into the shared token stack, and the LL parser continues the parsing process. During the whole process of analysing, the expression parser works with a token stack, which is passed by the LL parser, and its own stack, where it stores its terminals and nonterminals. During analysing, an abstract syntax tree is being created, resulting in the final nonterminal having an entire subtree, which is then passed along to the LL parser. If the expression parser comes across a statement block, control of the parsing process is passed back to the LL parser. In the case of the extensions, either operator entries were added to the table, or a custom set of rules, conditions, or bool variables were implemented in the algorithm to enable their functionalities.

## Semantic analysis

Declaration semantic checks are done during parsing. After the LL parser and expression parser finish fetching tokens from the lexer, the AST root is passed to the semantic analyzer. The semantic analyzer recursively travels the AST, checking for semantic rule violations, and inferring types when explicit type declarations are not used. When the semantic analysis finishes successfully, the now complete AST is passed to the code generator.
