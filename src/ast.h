#pragma once

#include "diagnostic.h"
#include <memory>
#include <string>
#include <vector>

enum class NodeKind {
    Program,
    Block,
    Declaration,
    Assignment,
    While,
    Binary,
    Unary,
    Identifier,
    Number,
    FloatLiteral,
    Character
};

enum class DataType {
    Unknown,
    Int16,
    Int32,
    UInt16,
    UInt32,
    Char,
    Float,
    Integer,
    Boolean
};

struct AstNode {
    NodeKind kind;
    Location location;
    std::string value; // variable name, operator, or literal
    DataType type = DataType::Unknown;
    int symbolId = -1; // assigned only during semantic analysis
    std::vector<std::unique_ptr<AstNode>> children;

    AstNode(NodeKind kind, Location where, std::string value = "");
};

using Ast = std::unique_ptr<AstNode>;
std::string nodeName(NodeKind kind);
std::string typeName(DataType type);
std::string formatAST(const AstNode& root);
