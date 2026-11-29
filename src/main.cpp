#include <iostream>
#include <vector>
#include "lexer.h"
#include "parser.h"
#include "symbol_table.h"
#include "code_gen.h"
#include "optimizer.h"
using namespace std;

int main() {
    string sourceCode = R"(
int16 x
int16 y
int16 z
x melado 10
y melado 20
z melado x * 1
z melado 2 + 3
z melado y + 0
)";

    vector<Token> tokens;

    // PHASE 1: LEXICAL ANALYSIS
    cout << "=========================================" << endl;
    cout << " PHASE 1: LEXICAL ANALYSIS (TOKENS) " << endl;
    cout << "=========================================" << endl;
    tokenize(sourceCode, tokens);
    for(int i = 0; i < tokens.size(); i++) {
        cout << "Token: " << tokens[i].type << " | Value: " << tokens[i].value << endl;
    }

    // PHASE 2: SYNTAX ANALYSIS
    cout << "\n=========================================" << endl;
    cout << " PHASE 2: SYNTAX ANALYSIS " << endl;
    cout << "=========================================" << endl;
    cout << "Checking grammar structure..." << endl;
    

    // PHASE 3: SEMANTIC ANALYSIS
    cout << "\n=========================================" << endl;
    cout << " PHASE 3: SEMANTIC ANALYSIS " << endl;
    cout << "=========================================" << endl;
    parse(tokens);
    cout << "Syntax and Semantic checks passed!" << endl;
    printSymbolTable();

    // PHASE 4: OPTIMIZED INTERMEDIATE CODE
    cout << "\n=========================================" << endl;
    cout << " PHASE 4: OPTIMIZED INTERMEDIATE CODE " << endl;
    cout << "=========================================" << endl;
    optimizeTAC(tacList);
    printTAC(tacList, "Optimized Three-Address Code");

    return 0;
}