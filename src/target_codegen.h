#ifndef TARGET_CODEGEN_H
#define TARGET_CODEGEN_H

#include <string>
#include <vector>
#include "code_gen.h" // To use the TAC struct
using namespace std;

void generateAssembly(vector<TAC>& tacList);
void simulateLinker();

#endif