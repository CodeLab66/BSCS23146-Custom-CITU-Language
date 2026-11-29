#include "code_gen.h"
#include <iostream>
using namespace std;

vector<TAC> tacList;
int tempCount = 0;

string newTemp() {
    tempCount++;
    return "t" + to_string(tempCount);
}

void emit(string result, string op, string arg1, string arg2) {
    TAC t;
    t.result = result;
    t.op = op;
    t.arg1 = arg1;
    t.arg2 = arg2;
    tacList.push_back(t);
}

void printTAC(vector<TAC>& list, string title) {
    cout << "\n--- " << title << " ---" << endl;
    for (int i = 0; i < list.size(); i++) {
        TAC t = list[i];
        if (t.op == "=") {
            cout << t.result << " = " << t.arg1 << endl;
        } else {
            cout << t.result << " = " << t.arg1 << " " << t.op << " " << t.arg2 << endl;
        }
    }
    cout << "--------------------------" << endl;
}