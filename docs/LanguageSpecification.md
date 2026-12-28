# RoboLang Language Specification 1.0

## Lexical rules

| Element | Rule |
|---|---|
| Keywords | `START STOP MOVE FORWARD BACKWARD TURN LEFT RIGHT WAIT INT PRINT IF THEN ELSE ENDIF`, capital letters only |
| IDENTIFIER | `[A-Za-z_][A-Za-z0-9_]*`, not a keyword, case-sensitive |
| INTEGER | `[0-9]+`, at most 2147483647 |
| STRING | `"..."` on one line, with the escapes `\n` `\t` `\"` `\\` |
| Operators | `+ - * / = == != < <= > >=` |
| Punctuation | `( ) ;` |
| Comment | `//` to the end of the line |

## Grammar (EBNF)

```
program     -> START block STOP EOF
block       -> statement*
statement   -> declaration | assignment | move | turn | wait | print | if
declaration -> INT IDENTIFIER "=" expression ";"
assignment  -> IDENTIFIER "=" expression ";"
move        -> MOVE ( FORWARD | BACKWARD ) expression ";"
turn        -> TURN ( LEFT | RIGHT ) ";"
wait        -> WAIT expression ";"
print       -> PRINT expression ";"
if          -> IF condition THEN block ( ELSE block )? ENDIF
condition   -> expression ( "==" | "!=" | "<" | "<=" | ">" | ">=" ) expression
expression  -> term ( ( "+" | "-" ) term )*
term        -> factor ( ( "*" | "/" ) factor )*
factor      -> INTEGER | STRING | IDENTIFIER | "(" expression ")" | "-" factor
```

The grammar is LL(1): one look-ahead token always selects the rule. `ELSE` and comments are small
additions to the proposal. Limits: 200 nesting levels and 1000 binary operators per statement.

## Semantic rules

1. A variable must be declared before it is used or assigned.
2. A visible name cannot be declared again. A variable declared inside an IF block is local to it.
3. Variables, arithmetic, conditions, MOVE and WAIT need INT values. Only PRINT accepts a STRING.
4. MOVE distances and WAIT times must be greater than 0.
5. Division by zero and results outside the 32-bit INT range are errors. `/` truncates toward zero.

Values are checked at compile time when they are known. After an IF, a variable stays known only if
both branches leave the same value in it; otherwise the compiler warns and the simulator checks the
value. Inside a block that is known not to run, a bad value is only a warning.

## Diagnostics

Format: `Semantic Error [M001] line 2, column 14: variable 'steps' is not declared`

| Code | Meaning |
|---|---|
| L001 | Invalid character |
| L002 | Unterminated string |
| L003 | Malformed number |
| L004 | Integer too large |
| L005 | Invalid escape sequence |
| S001 | Unexpected token |
| S002 | Missing `;` |
| S003 | Missing START |
| S004 | Missing STOP |
| S005 | Text after STOP |
| S006 | Not a statement |
| S007 | Missing ENDIF |
| S008 | Too deeply nested or too long |
| M001 | Undeclared variable |
| M002 | Duplicate declaration |
| M003 | Type mismatch |
| M004 | Invalid MOVE distance |
| M005 | Invalid WAIT time |
| M006 | Division by zero |
| M007 | Result outside the INT range |
| W001 | Value not known at compile time (warning) |
| W002 | Unused variable (warning) |
| W003 | Bad value in a block that does not run (warning) |
| R001 | Runtime: MOVE or WAIT value not positive |
| R002 | Runtime: division by zero |
| R003 | Runtime: result outside the INT range |

## Simulator

The robot starts at (0, 0) facing North. `FORWARD` and `BACKWARD` move along the heading and do not
change it. `TURN` rotates 90 degrees. The simulator never runs when the program has an error.
