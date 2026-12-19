#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include "lexer.h"
#include "parser.h"
#include "semantic_analyzer.h"
#include "code_gen.h"
#include "target_codegen.h"
#include "optimizer.h"
#include <iterator>

using namespace std;
namespace fs = filesystem;

int compileProgram(const string& sourceCode, const string& programName);

int main() {

    cout << "=================================\n";
    cout << "         CITU COMPILER\n";
    cout << "=================================\n";

    string programNumber;

    cout << "Enter program number: ";
    getline(cin, programNumber);

    // Validate program number.
    if (programNumber.empty() ||
        programNumber.find_first_not_of(
            "0123456789"
        ) != string::npos) {

        cerr << "Invalid program number.\n";
        return 1;
    }

    // Construct program name and file path.
    string programName = "program" + programNumber;

    fs::path filePath = fs::path("test") / (programName + ".citu");

    // Open the source file.
    ifstream file(filePath, ios::binary);

    if (!file) {
        cerr << "Error: Cannot open "
             << filePath.string() << '\n';

        return 1;
    }

    // Read the complete source file.
    string sourceCode(
        (istreambuf_iterator<char>(file)),
        istreambuf_iterator<char>()
    );

    if (file.bad()) {
        cerr << "Error reading source file.\n";
        return 1;
    }

    file.close();

    cout << "\nCompiling " << filePath.string()
         << "...\n";

    return compileProgram(sourceCode, programName);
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
                                "03-symbol-table.txt", "04-tac.txt", "04-assembly.s", "errors.txt"}) {
            fs::remove(folder / name);
        }

        // Phase 1: Source -> Tokens
        vector<Token> tokens = tokenize(sourceCode);
        saveText(
            folder / "01-tokens.txt", formatTokens(tokens)
        );

        // Phase 2: Tokens -> AST
        phase = "Syntax analysis";
        Ast ast = parse(tokens);
        saveText(
            folder / "02-ast.txt", formatAST(*ast)
        );

        // Phase 3: AST -> Type and scope validation + Symbol table
        phase = "Semantic analysis";
        SymbolTable symbols = analyze(*ast);
        saveText(
            folder / "03-symbol-table.txt", symbols.format()
        );

        // Phase 4: Validated AST + Symbol table -> Intermediate code
        phase = "Intermediate code generation";
        vector<TAC> tac = generateTAC(*ast, symbols);
        saveText(
            folder / "04-tac.txt", formatTAC(tac)
        );

        phase = "Assembly generation";
        string assembly = generateAssembly(tac);
        saveText(
            folder / "04-assembly.s", assembly
        );

        phase = "Code optimization";
        vector<TAC> optimizedTAC = optimizeTAC(tac);
        saveText(
            folder / "05-optimized-tac.txt",
            formatTAC(optimizedTAC)
        );

        phase = "Optimized assembly generation";
        string optimizedAssembly = generateAssembly(optimizedTAC);
        saveText(
            folder / "05-optimized-assembly.s", optimizedAssembly
        );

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
