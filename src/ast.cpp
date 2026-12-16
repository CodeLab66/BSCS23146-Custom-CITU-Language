#include "ast.h"
#include <sstream>
#include <utility>

using namespace std;

AstNode::AstNode(NodeKind k, Location where, string val)
    : kind(k), location(where), value(move(val)) {
}

string nodeName(NodeKind k) {
    switch (k) {
        case NodeKind::Program:
            return "Program";
        case NodeKind::Block:
            return "Block";
        case NodeKind::Declaration:
            return "Declaration";
        case NodeKind::Assignment:
            return "Assignment";
        case NodeKind::While:
            return "While";
        case NodeKind::Binary:
            return "Binary";
        case NodeKind::Unary:
            return "Unary";
        case NodeKind::Identifier:
            return "Identifier";
        case NodeKind::Number:
            return "Number";
        case NodeKind::FloatLiteral:
            return "FloatLiteral";
        case NodeKind::Character:
            return "Character";
    }
    throw logic_error("Unknown AST node.");
}

string typeName(DataType t) {
    switch (t) {
        case DataType::Unknown:
            return "unknown";
        case DataType::Int16:
            return "int16";
        case DataType::Int32:
            return "int32";
        case DataType::UInt16:
            return "uint16";
        case DataType::UInt32:
            return "uint32";
        case DataType::Char:
            return "char";
        case DataType::Float:
            return "float";
        case DataType::Integer:
            return "integer";
        case DataType::Boolean:
            return "bool";
    }
    throw logic_error("Unknown data type.");
}

namespace {
void printNode(ostringstream& out, const AstNode& node, int depth) {
    out << string(depth * 2, ' ') << nodeName(node.kind);
    if (!node.value.empty()) {
        out << " " << node.value;
    }
    if (node.type != DataType::Unknown) {
        out << " : " << typeName(node.type);
    }
    out << " @" << node.location.line << ':' << node.location.column << '\n';
    for (const auto& child : node.children) {
        printNode(out, *child, depth + 1);
    }
}
}

string formatAST(const AstNode& root) {
    ostringstream out;
    printNode(out, root, 0);
    return out.str();
}
