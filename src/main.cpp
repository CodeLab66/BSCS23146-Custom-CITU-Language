#include <iostream>
#include <vector>
#include "lexer.h"
#include "parser.h"
#include "symbol_table.h"
#include "code_gen.h" // Added for Phase 4

using namespace std;

int main() {
    string sourceCode = R"(
    int16 a
    int16 b
    int16 c
    a melado 2
    b melado 3
    c melado a * b + a - b
    )";

    vector<Token> tokens;

    cout << "--- Phase 4: Lexical & Semantic Analysis ---" << endl;
    tokenize(sourceCode, tokens);
    
    for (int i = 0; i < tokens.size(); i++) {
        cout << "Line " << tokens[i].line << " | Type: " << tokens[i].type
             << " | Value: '" << tokens[i].value << "'" << endl;
    }
    

    cout << "\n--- Phase 4: Syntax & Semantic Analysis ---" << endl;
    parse(tokens);
    cout << "SUCCESS: Code parsed and semantically verified!" << endl;

    printSymbolTable();
    printTAC();

    return 0;
}