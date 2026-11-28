#include "code_gen.h"
#include <iostream>

using namespace std;

int tempCount = 0;
int labelCount = 0;
vector<string> tacCode;

string newTemp() {
    return "t" + to_string(++tempCount);
}

string newLabel() {
    return "L" + to_string(++labelCount);
}

void emit(string instruction) {
    tacCode.push_back(instruction);
}

void printTAC() {
    cout << "\n--- Phase 4: Intermediate Code (TAC) ---" << endl;
    for (int i = 0; i < tacCode.size(); i++) {
        cout << tacCode[i] << endl;
    }
    cout << "----------------------------------------" << endl;
}