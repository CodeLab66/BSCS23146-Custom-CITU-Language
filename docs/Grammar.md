# Formal CITU context-free grammar (LL(1))

Start symbol: Program. Empty production: ε. End marker: $ (EOF).
Terminals are uppercase token names; non-terminals have mixed case.
The augmented input is parsed as Program followed by EOF. The lexer appends
EOF automatically, and parser.run() explicitly consumes it and checks there
are no further tokens. The character '$' in source is a lexical error.

## Production rules (BNF)

```text
Program        → Separators StatementList
Separators     → SEP Separators | ε
StatementList  → Statement StatementTail | ε
StatementTail  → SEP Separators StatementList | ε
Statement      → Declaration | Assignment | While | Block
Declaration    → Type ID
Type           → INT16 | INT32 | UINT16 | UINT32 | CHAR | FLOAT
Assignment     → ID MADALO Expression
While          → JABTAK LPAREN Expression RPAREN Separators Block
Block          → SHRO Separators StatementList KHTAM
Expression     → Additive ComparisonTail
ComparisonTail → RelOp Additive | ε
RelOp          → LT | GT | LE | GE | EQ | NE
Additive       → Term AdditiveTail
AdditiveTail   → PLUS Term AdditiveTail | MINUS Term AdditiveTail | ε
Term           → Unary TermTail
TermTail       → MULT Unary TermTail | DIV Unary TermTail | ε
Unary          → PLUS Unary | MINUS Unary | Factor
Factor         → ID | NUMBER | FLOAT_LITERAL | CHAR_LITERAL | LPAREN Expression RPAREN
```

The productions are implemented directly as recursive-descent functions in
`src/parser.cpp`. The compiler does not need a separate grammar input file.

## Grammar transformations

For arithmetic expressions a left-recursive formulation would be:
```text
Additive → Additive PLUS Term | Additive MINUS Term | Term
Term     → Term MULT Unary | Term DIV Unary | Unary
```
It is replaced with AdditiveTail and TermTail above. This removes left
recursion, while parser loops construct left-associative ASTs.

## Production to implementation mapping

| Production | parser.cpp function |
|---|---|
| Program | run() |
| Separators | separators() |
| StatementList, StatementTail | statementList() |
| Statement | statement() |
| Declaration, Type | declaration(), parseType() |
| Assignment | assignment() |
| While | whileStatement() |
| Block | block() |
| Expression, ComparisonTail, RelOp | expression(), expressionComparison() |
| Additive, AdditiveTail | additive() |
| Term, TermTail | term() |
| Unary | unary() |
| Factor | factor() |

The parser uses a single current token as lookahead. It does not access the
symbol table or the TAC generator. The semantics of types/scopes are handled
in Phase 3, not in grammar productions. The lexer applies a documented
lexical rule to suppress line breaks inside parentheses before parsing.
EOF serves as the unique end marker, not a literal source-file character.

## FIRST and FOLLOW sets

| Non-terminal | FIRST | FOLLOW |
|---|---|---|
| Program | { CHAR, FLOAT, ID, INT16, INT32, JABTAK, SEP, SHRO, UINT16, UINT32, epsilon } | { $ } |
| Separators | { SEP, epsilon } | { $, CHAR, FLOAT, ID, INT16, INT32, JABTAK, KHTAM, SHRO, UINT16, UINT32 } |
| StatementList | { CHAR, FLOAT, ID, INT16, INT32, JABTAK, SHRO, UINT16, UINT32, epsilon } | { $, KHTAM } |
| StatementTail | { SEP, epsilon } | { $, KHTAM } |
| Statement | { CHAR, FLOAT, ID, INT16, INT32, JABTAK, SHRO, UINT16, UINT32 } | { $, KHTAM, SEP } |
| Declaration | { CHAR, FLOAT, INT16, INT32, UINT16, UINT32 } | { $, KHTAM, SEP } |
| Type | { CHAR, FLOAT, INT16, INT32, UINT16, UINT32 } | { ID } |
| Assignment | { ID } | { $, KHTAM, SEP } |
| While | { JABTAK } | { $, KHTAM, SEP } |
| Block | { SHRO } | { $, KHTAM, SEP } |
| Expression | { CHAR_LITERAL, FLOAT_LITERAL, ID, LPAREN, MINUS, NUMBER, PLUS } | { $, KHTAM, RPAREN, SEP } |
| ComparisonTail | { EQ, GE, GT, LE, LT, NE, epsilon } | { $, KHTAM, RPAREN, SEP } |
| RelOp | { EQ, GE, GT, LE, LT, NE } | { CHAR_LITERAL, FLOAT_LITERAL, ID, LPAREN, MINUS, NUMBER, PLUS } |
| Additive | { CHAR_LITERAL, FLOAT_LITERAL, ID, LPAREN, MINUS, NUMBER, PLUS } | { $, EQ, GE, GT, KHTAM, LE, LT, NE, RPAREN, SEP } |
| AdditiveTail | { MINUS, PLUS, epsilon } | { $, EQ, GE, GT, KHTAM, LE, LT, NE, RPAREN, SEP } |
| Term | { CHAR_LITERAL, FLOAT_LITERAL, ID, LPAREN, MINUS, NUMBER, PLUS } | { $, EQ, GE, GT, KHTAM, LE, LT, MINUS, NE, PLUS, RPAREN, SEP } |
| TermTail | { DIV, MULT, epsilon } | { $, EQ, GE, GT, KHTAM, LE, LT, MINUS, NE, PLUS, RPAREN, SEP } |
| Unary | { CHAR_LITERAL, FLOAT_LITERAL, ID, LPAREN, MINUS, NUMBER, PLUS } | { $, DIV, EQ, GE, GT, KHTAM, LE, LT, MINUS, MULT, NE, PLUS, RPAREN, SEP } |
| Factor | { CHAR_LITERAL, FLOAT_LITERAL, ID, LPAREN, NUMBER } | { $, DIV, EQ, GE, GT, KHTAM, LE, LT, MINUS, MULT, NE, PLUS, RPAREN, SEP } |

The grammar has 46 production alternatives and no LL(1) prediction conflicts.
