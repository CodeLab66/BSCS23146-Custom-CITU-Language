# CITU Compiler
Muhammad Bilal | BSCS23146

A C++17 compiler with four phases: lexer, parser, semantic analysis and
intermediate code generation (TAC). There is no optimizer, executable
generation or linker.

## Run the compiler

From the project folder in Windows PowerShell (g++/MinGW installed):

```powershell
g++ -std=c++17 (Get-ChildItem src/*.cpp | Select-Object -ExpandProperty FullName) -o compiler.exe
.\compiler.exe
```

Linux, macOS or Git Bash:

```bash
g++ -std=c++17 src/*.cpp -o compiler
./compiler
```

In src/main.cpp, change `programNumber = 1` to select one of the five
hardcoded samples. Modify the selected string to enter your own program,
then rebuild and run. No input files, testing scripts or command arguments.

- Program 1: Arithmetic, six data types, and mixed float/integer calculations.
- Program 2: Nested loops and variable shadowing.
- Programs 3, 4 and 5: Examples of lexical, syntax and semantic errors, respectively.

## Output

For a valid program, only four files are generated:

```text
output/program1/
    01-tokens.txt
    02-ast.txt
    03-symbol-table.txt
    04-tac.txt
```

For an invalid program, errors.txt records the actual compiler error with
its line and column. Only the completed phases have output files.
The selected program's previous generated files are cleared before rerunning.

## Source files

| File | Purpose |
|---|---|
| main.cpp | Hardcoded program input and four-phase pipeline |
| lexer.h / lexer.cpp | Source to tokens, including EOF ($) |
| parser.h / parser.cpp | Recursive-descent grammar and AST |
| ast.h / ast.cpp | AST structure and display |
| semantic_analyzer.h / .cpp | Type and declaration checks |
| symbol_table.h / .cpp | Variable declarations, IDs and scope lookup |
| code_gen.h / .cpp | Annotated AST and symbol table to TAC |
| diagnostic.h | Error location and message |

The AST describes the structure of the program; the symbol table records
declarations, types and scopes. Semantic analysis annotates the original AST
in memory, so no second AST file is generated. Scope 0 is global.
In TAC, %name#ID identifies a variable uniquely (the ID matches the symbol table).
%t1, %t2, etc. are temporaries; L1, L2, etc. are labels. I2F converts an
integer to float; f+, f-, f*, f/ are floating-point operations.
Quadruples are stored internally as (op, arg1, arg2, result);
only readable TAC is exported.

See docs/Grammar.md for the grammar productions and FIRST/FOLLOW sets.
See docs/Language_Specification.md for the language rules.
This project ends at raw TAC, not native assembly.
