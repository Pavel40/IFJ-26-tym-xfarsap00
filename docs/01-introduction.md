# Introduction

## Work distribution

The work distribution goes as follows:

- Farsa Pavel - **symbol table, LL parser, stack, semantic analysis**
- Kubacka Gregor - **lexer, end-to-end tests**
- Šmíd Jindřich - **code generator, error handling, technical side of the documentation**
- Vattai Dominik - **abstract syntax tree, expression analysis**

## Collaboration

We used our own private Discord server as the main stream of communication.
Team meetings were held either in person or online as needed.

For pull requests we assessed a condition, that at least one member has to review and approve beforing merging.

## Testing

We did only 2 types of testing of our code:

- **Unit/White-box** - Criterion tests
- **E2E/Black-box** - script with inputs and their expected outputs

Unit tests for a module were created by the author of that module.
E2E tests were implemented by one person for the whole compiler.

## Code formatting

Modified Google preset from ClangFormat was used for code formatting.
The modifications are:

- maximum of 120 characters on one line
- auto newline at the end of file

We also created a `.editorconfig` file with the same rules.
We automated the code formatting with the `format` Makefile target.
