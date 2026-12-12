#include "target_codegen.h"
#include <iostream>
using namespace std;

void generateAssembly(vector<TAC>& tacList) {
    cout << "\n; ==========================================" << endl;
    cout << "; TARGET CODE GENERATION (x86 Assembly)" << endl;
    cout << "; ==========================================" << endl;
    
    cout << "section .data" << endl;
    // Declare all variables used in the TAC
    cout << "    x dd 0" << endl;
    cout << "    y dd 0" << endl;
    cout << "    z dd 0" << endl;
    cout << "    t1 dd 0" << endl;
    cout << "    t2 dd 0" << endl;
    cout << "    t3 dd 0" << endl;

    cout << "\nsection .text" << endl;
    cout << "    global _start" << endl;
    cout << "_start:" << endl;

    // Translate TAC to Assembly
    for (int i = 0; i < tacList.size(); i++) {
        TAC t = tacList[i];
        cout << "\n    ; " << t.result << " = " << t.arg1;
        if (t.op != "=") cout << " " << t.op << " " << t.arg2;
        cout << endl;

        if (t.op == "=") {
            cout << "    mov eax, [" << t.arg1 << "]" << endl;
            cout << "    mov [" << t.result << "], eax" << endl;
        } 
        else if (t.op == "+") {
            cout << "    mov eax, [" << t.arg1 << "]" << endl;
            cout << "    add eax, [" << t.arg2 << "]" << endl;
            cout << "    mov [" << t.result << "], eax" << endl;
        } 
        else if (t.op == "-") {
            cout << "    mov eax, [" << t.arg1 << "]" << endl;
            cout << "    sub eax, [" << t.arg2 << "]" << endl;
            cout << "    mov [" << t.result << "], eax" << endl;
        } 
        else if (t.op == "*") {
            cout << "    mov eax, [" << t.arg1 << "]" << endl;
            cout << "    imul eax, [" << t.arg2 << "]" << endl;
            cout << "    mov [" << t.result << "], eax" << endl;
        }
    }

    cout << "\n    ; Exit program" << endl;
    cout << "    mov eax, 1" << endl;
    cout << "    int 0x80" << endl;
    cout << "; ==========================================" << endl;
}

void simulateLinker() {
    cout << "\n=========================================" << endl;
    cout << " PHASE 6: LINKER SIMULATION " << endl;
    cout << "=========================================" << endl;
    cout << "[Linker] Resolving external symbols..." << endl;
    cout << "[Linker] Linking standard C++ libraries (iostream, vector)..." << endl;
    cout << "[Linker] Combining object files (main.o, lexer.o, parser.o)..." << endl;
    cout << "[Linker] Generating final executable: compiler.exe" << endl;
    cout << "SUCCESS: Executable generated successfully!" << endl;
    cout << "=========================================" << endl;
}