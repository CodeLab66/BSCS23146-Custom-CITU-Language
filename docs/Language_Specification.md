# CITU language specification

Scope: Phase 1 (lexical analysis), Phase 2 (syntax analysis), Phase 3 (semantic
analysis), Phase 4 (intermediate and target assembly generation). No further compiler
phases are part of this project.

## Vocabulary

CITU is a case-sensitive, procedural language. Its reserved words are:
- `madalo` (assignment), `jabtak` (while), `shro` (block start), `khtam` (block end)
- `int16`, `int32`, `uint16`, `uint32`, `char`, `float` (declaration types)

Identifiers begin with a letter or underscore and continue with letters, digits
or underscores. Integer literals are decimal digits (unary signs are separate
tokens). Floating-point literals include decimal forms such as `3.14`, `.5`,
`5.`, and scientific notation such as `1.25e2` or `2.5E-1`. Character literals use single quotes, e.g. `'A'`; supported escapes are
`\\n`, `\\t`, `\\r`, `\\0`, escaped backslash and escaped single quote.
Identifiers and literal text are ASCII; character literals are printable ASCII
or the listed escapes. Single-line comments start with `//`.

Spaces, tabs and CR in CRLF are ignored. Newline and semicolon produce SEP
tokens. Newlines inside parentheses are ignored. Multiple separators are
allowed, including between a loop condition and its block. Statements must be
separated by newline or semicolon, except directly before a closing `khtam` or
EOF. Blocks may be empty. The lexer automatically appends one EOF token with
display value `$`; the programmer does NOT write a dollar sign.

## Types and semantic rules

| Type | Range |
|---|---|
| int16 | -32768 to 32767 |
| int32 | -2147483648 to 2147483647 |
| uint16 | 0 to 65535 |
| uint32 | 0 to 4294967295 |
| char | ASCII byte (0–127) |
| float | IEEE 754 binary32, finite magnitudes up to about 3.4028235e38; about 7 significant decimal digits |

Declarations introduce zero-initialized variables (NUL for char, 0.0 for float). Declarations
must precede use. Each block owns a separate lexical scope; nested declarations
may shadow outer names, and sibling scopes may reuse names. A declaration in
a closed scope is not accessible outside it.

Arithmetic operates on integers using signed 64-bit intermediate values.
Literal magnitude must fit signed 64-bit positive range; unary minus is parsed
separately. Integer division truncates toward zero. Signed and unsigned numeric
types may be assigned to each other when values fit the target range; the
semantic analyzer checks constant expressions, literal ranges, incompatible
types, and division by a known zero. Variable-dependent overflow, division by
zero and assignment range checks are runtime obligations of the TAC semantics
(not statically guaranteed). The validation-only evaluation of constant
expressions does not change the AST or eliminate TAC instructions.

Float arithmetic and comparisons operate on binary32 values. If either operand
is float, integer operands are promoted to float once and the operation is
rounded to binary32; raw TAC explicitly uses I2F and float operators (f+, f-,
f*, f/, and f-prefixed comparisons). Unary + and - also support float.
Finite subnormal literals are supported; nonzero literals that round to zero
and literals that overflow are rejected. Constant float arithmetic overflow
and division by zero are rejected; dynamic overflow/division by zero are
runtime obligations. Binary32 rounding (e.g. 16777217.0 becoming 16777216.0)
is expected. Float assignment accepts integer or float expressions. Integer
assignment does not implicitly truncate float expressions. Integer-only
division remains integer division even when its result is assigned to float.

The comparison operators are <, >, <=, >=, ==, !=. Numeric comparisons produce
an internal boolean value (not a declared data type). Only == and != are
allowed on two chars. Arithmetic does not implicitly convert chars or bools.
Char assignments require char expressions. A loop condition accepts a numeric
value (nonzero = true) or a boolean. Comparison chaining is not supported.
Nested comparisons with incompatible operands are semantic errors.

Precedence from highest to lowest: parentheses/atoms, unary +/-, binary */ ,
binary +/-, then comparison. Arithmetic binary operators are left associative.
Only while control flow is supported; no if-else, for, arrays or functions.

## Example

```text
int16 x
int16 answer
char letter
x madalo 5
answer madalo 2 + 3 * 4
letter madalo 'A'
jabtak (x > 0)
shro
    x madalo x - 1
khtam
```

## Compiler phases

Source code is hardcoded in main.cpp. Each phase receives its previous phase's
output in memory. The parser creates one AST. Semantic analysis annotates that
same AST with resolved symbol IDs and expression types while building the
symbol table. The intermediate code generator consumes both. Target code
generation translates the TAC to x86-64 assembly, including checks for
variable-dependent arithmetic and range errors. The compiler saves its
output files in output/programN and stops at the first compilation error.
