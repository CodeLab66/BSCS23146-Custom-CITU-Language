#pragma once

#include "ast.h"
#include "lexer.h"

// Phase 2: receives tokens only; builds a syntax tree, never emits TAC.
Ast parse(const std::vector<Token>& tokens);
