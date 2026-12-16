#pragma once

#include "code_gen.h"

// Phase 4: translate TAC to x86-64 assembly (GNU assembler, Intel syntax).
std::string generateAssembly(const std::vector<TAC>& code);
