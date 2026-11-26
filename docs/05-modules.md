# Modules

- `ast.{h, c}` - Abstract syntax tree - internal source code representation built by the parser and the semantic analyzer.
- `codegen.{h, c}` - Output code generator - prints code to `stderr` based on the AST.
- `error.{h, c}` - Common error functions, used by all modules to print error messages to stderr and exit the program with an appropriate exit message.
- `expr_parser.{h, c}` - Precedential analysis based expression parser.
- `hashtable.{h, c}` - Generic open-addressed hash table implementation.
- `lexer.{h, c}` - Lexical analyzer - reads from `stdin` and returns tokens.
- `main.c` - Entry point of the compiler - initializes all required structures, calls the public functions of the compiler modules, then destroys the structures at the end.
- `parser.{h, c}` - LL grammar based structure parser.
- `semantic.{h, c}` - Semantic analyzer - checks the AST built by the LL and expression parsers.
- `stack.{h, c}` - Generic stack data type implementation.
- `symtable.{h, c}` - Symbol table tree implementation utilizing the hash table.
- `tokens.h` - Token type definitions.
