# Compiler diagram

![Compiler diagram](compiler-diagram.pdf){#fig:compiler-diagram}

A simplified diagram of our compiler can be seen in the [first figure](#fig:compiler-diagram).

The lexical analysis module reads the source code (IFJ26) from `stdin`.
Lexer then creates tokens based on the provided source code and passes them to the parser.
Parser is divied into LL and expression parser.
These two exchange tokens between each other through the token stack.
They construct the abstract syntax tree (AST) and add scopes and symbols to the symbol table.
The moment AST is complete it is passed to the semantic analysis module.
When the semantic analysis is complete, the AST is provided to code generator.
Code generator goes through the whole tree recursively and prints the target code (IFJcode26) to `stdout`.

All of these modules print error messages to `stderr` and exit with fitting return code in case of an error.
