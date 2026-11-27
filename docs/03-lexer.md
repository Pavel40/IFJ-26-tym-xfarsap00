# Lexical analysis

The lexer is a finite automaton that gives the parser one token at a time.
The automaton is split into seven parts, and all of them start in the state `S`.

## Differences from a standard finite automaton

The lexer is based on a deterministic finite automaton with a few extra variables.
Sets of characters are written like in regular expressions, for example `[0-9]`.
Conditions on variables are also written in square brackets, for example `[depth>1]`.
If a transition has several lines, each line is a separate option leading to the same state, and any one of them is enough.
The text after ` / ` is an action done during the transition, for example `depth++` or `unget`.

The lexer detects the end of a token by reading one character ahead.
If the character does not belong to the current token, it is returned to the input.

For block comments, the lexer uses two extra variables. The first variable, `depth`, stores how many comment levels are currently open.
Comments can be nested without a limit, which cannot be handled by a finite number of states alone.
The second variable, `nl`, records whether the comment contains a newline. If it does, the comment acts like
the end of a line, so only whitespace and other comments may follow it until the next newline.

Some tokens are recognized only after reading their full text.
Keywords are first read as identifiers and then checked against a keyword table.

Indentation is handled outside the automaton, in `get_next_token()`. This function skips unneeded
end-of-line tokens and uses a stack of indentation levels to create `INDENT` and `DEDENT` tokens.

When the lexer reaches the error state, it prints the position and an error message,
then ends the program with exit code 1.

<!-- Keep the empty lines between figure includes otherwise there wont be a Figure X: Y description!!! -->

![Lexer FSM 1](lexer-fsm-1.pdf){#fig:lexer-fsm-1}

![Lexer FSM 2](lexer-fsm-2.pdf){#fig:lexer-fsm-2}

![Lexer FSM 3](lexer-fsm-3.pdf){#fig:lexer-fsm-3}

![Lexer FSM 4](lexer-fsm-4.pdf){#fig:lexer-fsm-4}

![Lexer FSM 5](lexer-fsm-5.pdf){#fig:lexer-fsm-5}

![Lexer FSM 6](lexer-fsm-6.pdf){#fig:lexer-fsm-6}

![Lexer FSM 7](lexer-fsm-7.pdf){#fig:lexer-fsm-7}

