#include "optimizer.h"
#include <iostream>
#include <cstdlib> 

using namespace std;

bool isNumber(const string& s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (!isdigit(c) && c != '-') return false;
    }
    return true;
}

void optimizeTAC(vector<TAC>& tacList) {
    vector<TAC> optimizedList;

    for (int i = 0; i < tacList.size(); i++) {
        TAC current = tacList[i];
        bool optimized = false;

        // 1. CONSTANT FOLDING
        if (isNumber(current.arg1) && isNumber(current.arg2)) {
            int val1 = stoi(current.arg1);
            int val2 = stoi(current.arg2);
            int res = 0;

            if (current.op == "+") { res = val1 + val2; optimized = true; }
            else if (current.op == "-") { res = val1 - val2; optimized = true; }
            else if (current.op == "*") { res = val1 * val2; optimized = true; }
            else if (current.op == "/" && val2 != 0) { res = val1 / val2; optimized = true; }

            if (optimized) {
                current.arg1 = to_string(res);
                current.arg2 = "";
                current.op = "="; 
            }
        }

        // 2. ALGEBRAIC SIMPLIFICATION
        if (!optimized) {
            if (current.op == "*" && current.arg2 == "1") {
                current.op = "="; current.arg2 = ""; optimized = true;
            }
            else if (current.op == "*" && current.arg1 == "1") {
                current.op = "="; current.arg1 = current.arg2; current.arg2 = ""; optimized = true;
            }
            else if (current.op == "+" && current.arg2 == "0") {
                current.op = "="; current.arg2 = ""; optimized = true;
            }
        }

        optimizedList.push_back(current);
    }

    tacList = optimizedList;
}