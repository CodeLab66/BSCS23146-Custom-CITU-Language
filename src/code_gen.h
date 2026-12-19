#pragma once

#include "symbol_table.h"
#include <vector>

// Quadruple form; unused fields are empty.
struct TAC {
    std::string op;
    std::string arg1;
    std::string arg2;
    std::string result;

    DataType resultType = DataType::Unknown;
};

// Phase 4: consumes the validated AST and its resolved symbol table.
std::vector<TAC> generateTAC(const AstNode& ast, const SymbolTable& symbols);
std::string formatTAC(const std::vector<TAC>& instructions);
