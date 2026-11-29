#ifndef CODEGEN_H
#define CODEGEN_H

#include <string>
#include <vector>
using namespace std;

struct TAC {
    string result;
    string op;
    string arg1;
    string arg2;
};

extern vector<TAC> tacList;
extern int tempCount;

string newTemp();
void emit(string result, string op, string arg1, string arg2);
void printTAC(vector<TAC>& list, string title);
void optimizeTAC(vector<TAC>& tacList); // Added optimization function here

#endif