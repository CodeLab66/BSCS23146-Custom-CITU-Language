#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "code_gen.h"  // This imports the TAC struct so we don't duplicate it
#include <vector>
using namespace std;

void optimizeTAC(vector<TAC>& tacList);

#endif