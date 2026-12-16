#pragma once

#include "diagnostic.h"
#include <string>
#include <vector>

enum class TokenKind {
    End,
    Separator,
    Identifier,
    Number,
    FloatLiteral,
    Character,
    Jabtak,
    Shro,
    Khtam,
    Madalo,
    Int16,
    Int32,
    UInt16,
    UInt32,
    Char,
    Float,
    Plus,
    Minus,
    Multiply,
    Divide,
    LeftParen,
    RightParen,
    Less,
    Greater,
    LessEqual,
    GreaterEqual,
    Equal,
    NotEqual
};

struct Token {
    TokenKind kind;
    std::string value;
    Location location;
};

// Phase 1: the only compiler phase that receives source characters.
std::vector<Token> tokenize(const std::string& source);
std::string tokenName(TokenKind kind);
std::string formatTokens(const std::vector<Token>& tokens);
