#include "optimizer.h"
#include <iostream>
#include <cstdlib>
#include <cctype>
using namespace std;

bool isNumber(const string& s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (!isdigit(c) && c != '-') return false;
    }
    return true;
}

void optimizeTAC(vector<TAC>& tacList) {
    
    // ==========================================
    // PASS 1: OPTIMIZER 1 (CONSTANT FOLDING)
    // Runs on ALL lines first
    // ==========================================
    cout << "\n[Running Optimizer 1: Constant Folding...]" << endl;
    for (int i = 0; i < tacList.size(); i++) {
        TAC& current = tacList[i]; // Use reference to modify directly
        
        if (isNumber(current.arg1) && isNumber(current.arg2)) {
            int val1 = stoi(current.arg1);
            int val2 = stoi(current.arg2);
            int res = 0;
            bool optimized = false;

            if (current.op == "+") { res = val1 + val2; optimized = true; }
            else if (current.op == "-") { res = val1 - val2; optimized = true; }
            else if (current.op == "*") { res = val1 * val2; optimized = true; }
            else if (current.op == "/" && val2 != 0) { res = val1 / val2; optimized = true; }

            if (optimized) {
                cout << "  -> Optimized: " << current.result << " = " << current.arg1 << " " << current.op << " " << current.arg2 << "  to  " << res << endl;
                current.arg1 = to_string(res);
                current.arg2 = "";
                current.op = "=";
            }
        }
    }

    // ==========================================
    // PASS 2: OPTIMIZER 2 (ALGEBRAIC SIMPLIFICATION)
    // Runs on ALL lines after Optimizer 1 is finished
    // ==========================================
    cout << "\n[Running Optimizer 2: Algebraic Simplification...]" << endl;
    for (int i = 0; i < tacList.size(); i++) {
        TAC& current = tacList[i]; // Use reference to modify directly
        bool optimized = false;

        if (current.op == "*" && current.arg2 == "1") {
            cout << "  -> Optimized: " << current.result << " = " << current.arg1 << " * 1  to  " << current.arg1 << endl;
            current.op = "="; current.arg2 = ""; optimized = true;
        }
        else if (current.op == "*" && current.arg1 == "1") {
            cout << "  -> Optimized: " << current.result << " = 1 * " << current.arg2 << "  to  " << current.arg2 << endl;
            current.op = "="; current.arg1 = current.arg2; current.arg2 = ""; optimized = true;
        }
        else if (current.op == "+" && current.arg2 == "0") {
            cout << "  -> Optimized: " << current.result << " = " << current.arg1 << " + 0  to  " << current.arg1 << endl;
            current.op = "="; current.arg2 = ""; optimized = true;
        }
    }
}