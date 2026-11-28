#ifndef CODE_GEN_H
#define CODE_GEN_H

#include <string>
#include <vector>
using namespace std;

extern int tempCount;
extern int labelCount;
extern vector<string> tacCode;

string newTemp();
string newLabel();
void emit(string instruction);
void printTAC();

#endif