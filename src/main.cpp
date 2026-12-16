#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include "lexer.h"
#include "parser.h"
#include "semantic_analyzer.h"
#include "code_gen.h"

using namespace std;
namespace fs = filesystem;

int compileProgram(const string& sourceCode, const string& programName);

int main() {
    int programNumber = 1;

    string program1 = R"(// Arithmetic and all six data types
    int16 a
    int32 b
    uint16 quantity
    uint32 total
    float price
    float cost
    char grade
    a madalo 2 + 3 * 4
    b madalo (a + 6) / 2
    quantity madalo 3
    total madalo quantity * b
    price madalo 2.5
    cost madalo quantity * price + 0.25
    grade madalo 'A'
    )";

    string program2 = R"(// Nested loops and variable scopes
    int16 i
    int16 total
    int16 j
    i madalo 3
    total madalo 0
    j madalo 99
    jabtak (i > 0) shro
        int16 j
        j madalo 2
        jabtak (j != 0) shro
            total madalo total + 1
            j madalo j - 1
        khtam
        i madalo i - 1
    khtam
    )";

    string program3 = R"(// Lexical error: invalid character
    int16 x
    x madalo @
    )";

    string program4 = R"(// Syntax error: missing khtam
    int16 x
    x madalo 3
    jabtak (x > 0) shro
        x madalo x - 1
    )";

    string program5 = R"(// Semantic error: x is out of scope
    shro
        int16 x
        x madalo 5
    khtam
    x madalo 10
    )";

    switch (programNumber) {
        case 1:
            return compileProgram(program1, "program1");
        case 2:
            return compileProgram(program2, "program2");
        case 3:
            return compileProgram(program3, "program3");
        case 4:
            return compileProgram(program4, "program4");
        case 5:
            return compileProgram(program5, "program5");
        default:
            cerr << "Choose a program number from 1 to 5.\n";
            return 1;
    }
}

// Save a compiler output as a text file.
void saveText(const fs::path& fileName, const string& text) {
    ofstream file(fileName);
    if (!file) {
        throw runtime_error("Cannot open " + fileName.string());
    }
    file << text;
    file.close();
    if (!file) {
        throw runtime_error("Cannot write " + fileName.string());
    }
}

// The compiler pipeline: every phase receives the previous phase's result.
int compileProgram(const string& sourceCode, const string& programName) {
    fs::path folder = fs::path("output") / programName;
    string phase = "Lexical analysis";

    try {
        fs::create_directories(folder);

        // Remove old compiler outputs so a failed run cannot leave stale results.
        for (const char* name : {"01-tokens.txt", "02-ast.txt",
                                "03-symbol-table.txt", "04-tac.txt", "errors.txt"}) {
            fs::remove(folder / name);
        }

        // Phase 1: Source -> Tokens
        vector<Token> tokens = tokenize(sourceCode);
        saveText(folder / "01-tokens.txt", formatTokens(tokens));

        // Phase 2: Tokens -> AST
        phase = "Syntax analysis";
        Ast ast = parse(tokens);
        saveText(folder / "02-ast.txt", formatAST(*ast));

        // Phase 3: AST -> Type and scope validation + Symbol table
        phase = "Semantic analysis";
        SymbolTable symbols = analyze(*ast);
        saveText(folder / "03-symbol-table.txt", symbols.format());

        // Phase 4: Validated AST + Symbol table -> Intermediate code
        phase = "Intermediate code generation";
        vector<TAC> tac = generateTAC(*ast, symbols);
        saveText(folder / "04-tac.txt", formatTAC(tac));

        cout << "Output saved in " << folder.string() << '\n';
        return 0;
    }
    catch (const CompileError& error) {
        string message = phase + " error (line " + to_string(error.location.line)
                       + ", column " + to_string(error.location.column) + "): "
                       + error.what() + "\n";
        saveText(folder / "errors.txt", message);
        cerr << message;
        return 1;
    }
    catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
