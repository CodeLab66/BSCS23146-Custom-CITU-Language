#pragma once

#include "symbol_table.h"

// Phase 3: validate and annotate the same AST, and return its symbol table.
SymbolTable analyze(AstNode& ast);
