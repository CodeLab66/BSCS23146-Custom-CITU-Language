#include "semantic_analyzer.h"
#include <cstdint>
#include <cmath>
#include <cstdlib>
#include <variant>
#include <limits>
#include <optional>
#include <utility>

using namespace std;

namespace {
using I = int64_t;
using Constant = variant<I, float>;
using Maybe = optional<Constant>;
static_assert(numeric_limits<float>::is_iec559 && numeric_limits<float>::digits == 24
              && numeric_limits<float>::max_exponent == 128, "CITU requires IEEE 754 binary32 float.");
constexpr I lo = numeric_limits<I>::min();
constexpr I hi = numeric_limits<I>::max();

bool integerType(DataType t) {
    return t == DataType::Int16 || t == DataType::Int32 || t == DataType::UInt16 ||
           t == DataType::UInt32 || t == DataType::Integer;
}

bool numericType(DataType t) {
    return integerType(t) || t == DataType::Float;
}

float asFloat(const Constant& v) {
    return holds_alternative<float>(v) ? get<float>(v) : static_cast<float>(get<I>(v));
}

bool isZero(const Constant& v) {
    return holds_alternative<float>(v) ? get<float>(v) == 0.0f : get<I>(v) == 0;
}

float parseFloat(const AstNode& n) {
    char* end = nullptr;
    float value = strtof(n.value.c_str(), &end);
    if (end != n.value.c_str() + n.value.size() || !isfinite(value)) {
        throw CompileError(n.location, "Float literal is out of range.");
    }
    // Finite nonzero subnormals are allowed; reject a nonzero magnitude
    // that rounds all the way to zero. Zero itself (e.g. 0e-999) is valid.
    if (value == 0.0f) {
        auto exponent = n.value.find_first_of("eE");
        string significand = n.value.substr(0, exponent);
        if (significand.find_first_of("123456789") != string::npos) {
            throw CompileError(n.location, "Float literal underflows to zero.");
        }
    }
    return value;
}

Constant floatArithmetic(const AstNode& n, float a, float b) {
    const auto& op = n.value;
    if (op == "<") {
        return I(a < b);
    }
    if (op == ">") {
        return I(a > b);
    }
    if (op == "<=") {
        return I(a <= b);
    }
    if (op == ">=") {
        return I(a >= b);
    }
    if (op == "==") {
        return I(a == b);
    }
    if (op == "!=") {
        return I(a != b);
    }
    if (op == "/" && b == 0.0f) {
        throw CompileError(n.location, "Division by constant zero.");
    }
    float value;
    if (op == "+") {
        value = a + b;
    }
    else if (op == "-") {
        value = a - b;
    }
    else if (op == "*") {
        value = a * b;
    }
    else if (op == "/") {
        value = a / b;
    }
    else {
        throw logic_error("Unknown float operator.");
    }
    if (!isfinite(value)) {
        throw CompileError(n.location, "Constant float arithmetic overflow.");
    }
    return value;
}

bool comparison(const string& op) {
    return op == "<" || op == ">" || op == "<=" || op == ">=" || op == "==" || op == "!=";
}

bool fits(I value, DataType type) {
    switch (type) {
        case DataType::Int16:
            return value >= -32768 && value <= 32767;
        case DataType::Int32:
            return value >= -2147483648LL && value <= 2147483647LL;
        case DataType::UInt16:
            return value >= 0 && value <= 65535;
        case DataType::UInt32:
            return value >= 0 && value <= 4294967295LL;
        default:
            return false;
    }
}

I constantArithmetic(const AstNode& n, I a, I b) {
    const string& op = n.value;
    auto overflow = [&]() -> I {
        throw CompileError(n.location, "Constant integer arithmetic overflow.");
    };
    if (op == "+") {
        if ((b > 0 && a > hi - b) || (b < 0 && a < lo - b)) {
            return overflow();
        }
        return a + b;
    }
    if (op == "-") {
        if ((b < 0 && a > hi + b) || (b > 0 && a < lo + b)) {
            return overflow();
        }
        return a - b;
    }
    if (op == "*") {
        if (a > 0) {
            if ((b > 0 && a > hi / b) || (b < 0 && b < lo / a)) {
                return overflow();
            }
        }
        else if (a < 0) {
            if ((b > 0 && a < lo / b) || (b < 0 && a < hi / b)) {
                return overflow();
            }
        }
        return a * b;
    }
    if (op == "/") {
        if (b == 0) {
            throw CompileError(n.location, "Division by constant zero.");
        }
        if (a == lo && b == -1) {
            return overflow();
        }
        return a / b;
    }
    if (op == "<") {
        return a < b;
    }
    if (op == ">") {
        return a > b;
    }
    if (op == "<=") {
        return a <= b;
    }
    if (op == ">=") {
        return a >= b;
    }
    if (op == "==") {
        return a == b;
    }
    if (op == "!=") {
        return a != b;
    }
    throw logic_error("Unknown expression operator.");
}

class Analyzer {
    SymbolTable symbols;

    // Constant evaluation is used solely for error/range validation.
    // The original expression tree remains intact; no optimization is performed.
    Maybe expression(AstNode& node) {
        switch (node.kind) {
            case NodeKind::Number: {
                node.type = DataType::Integer;
                try {
                    return Constant{static_cast<I>(stoll(node.value))};
                }
                catch (const out_of_range&) {
                    throw CompileError(node.location, "Integer literal exceeds signed 64-bit range.");
                }
            }
            case NodeKind::FloatLiteral:
                node.type = DataType::Float;
                return Constant{parseFloat(node)};
            case NodeKind::Character:
                node.type = DataType::Char;
                return {};
            case NodeKind::Identifier: {
                const auto& symbol = symbols.lookupSymbol(node.value, node.location);
                node.symbolId = symbol.id;
                node.type = symbol.type;
                return {};
            }
            case NodeKind::Unary: {
                auto& child = *node.children.at(0);
                Maybe value = expression(child);
                if (!numericType(child.type)) {
                    throw CompileError(node.location, "Unary arithmetic requires a numeric operand.");
                }
                node.type = child.type == DataType::Float ? DataType::Float : DataType::Integer;
                if (!value) {
                    return {};
                }
                if (node.value == "-") {
                    if (node.type == DataType::Float) {
                        return Constant{-asFloat(*value)};
                    }
                    I v = get<I>(*value);
                    if (v == lo) {
                        throw CompileError(node.location, "Constant integer arithmetic overflow.");
                    }
                    return Constant{-v};
                }
                return value;
            }
            case NodeKind::Binary: {
                auto& left = *node.children.at(0);
                auto& right = *node.children.at(1);
                Maybe a = expression(left);
                Maybe b = expression(right);
                bool relation = comparison(node.value);
                bool bothNumeric = numericType(left.type) && numericType(right.type);
                bool floating = left.type == DataType::Float || right.type == DataType::Float;
                bool charEquality = (node.value == "==" || node.value == "!=") &&
                                    left.type == DataType::Char && right.type == DataType::Char;
                if (!bothNumeric && !charEquality) {
                    throw CompileError(node.location, "Incompatible operands for '" + node.value + "': " +
                                       typeName(left.type) + " and " + typeName(right.type) + ".");
                }
                node.type = relation ? DataType::Boolean : (floating ? DataType::Float : DataType::Integer);
                if (node.value == "/" && b && isZero(*b)) {
                    throw CompileError(node.location, "Division by constant zero.");
                }
                if (a && b) {
                    if (floating) {
                        return floatArithmetic(node, asFloat(*a), asFloat(*b));
                    }
                    return Constant{constantArithmetic(node, get<I>(*a), get<I>(*b))};
                }
                return {};
            }
            default:
                throw logic_error("Invalid expression AST.");
        }
    }

    void statement(AstNode& node) {
        switch (node.kind) {
            case NodeKind::Program:
                for (auto& child : node.children) {
                    statement(*child);
                }
                break;
            case NodeKind::Block:
                symbols.enterScope();
                for (auto& child : node.children) {
                    statement(*child);
                }
                symbols.leaveScope();
                break;
            case NodeKind::Declaration:
                node.symbolId = symbols.insertSymbol(node.value, node.type, node.location);
                break;
            case NodeKind::Assignment: {
                const auto& target = symbols.lookupSymbol(node.value, node.location);
                node.symbolId = target.id;
                node.type = target.type;
                auto& expr = *node.children.at(0);
                Maybe value = expression(expr);
                if (target.type == DataType::Char) {
                    if (expr.type != DataType::Char) {
                        throw CompileError(node.location,
                                           "Cannot assign " + typeName(expr.type) + " to char.");
                    }
                }
                else if (target.type == DataType::Float) {
                    if (!numericType(expr.type)) {
                        throw CompileError(node.location,
                                           "Cannot assign " + typeName(expr.type) + " to float.");
                    }
                }
                else {
                    if (!integerType(expr.type)) {
                        throw CompileError(node.location,
                                           "Cannot assign " + typeName(expr.type) +
                                           " to " + typeName(target.type) + ".");
                    }
                    if (value && !fits(get<I>(*value), target.type)) {
                        throw CompileError(node.location,
                                           "Constant assignment is out of range for " +
                                           typeName(target.type) + ".");
                    }
                }
                break;
            }
            case NodeKind::While: {
                auto& condition = *node.children.at(0);
                expression(condition);
                if (!numericType(condition.type) && condition.type != DataType::Boolean) {
                    throw CompileError(condition.location, "Loop condition must be numeric or boolean.");
                }
                statement(*node.children.at(1));
                break;
            }
            default:
                throw logic_error("Invalid statement AST.");
        }
    }
public:
    SymbolTable run(AstNode& ast) {
        statement(ast);
        return move(symbols);
    }
};
}

SymbolTable analyze(AstNode& ast) {
    return Analyzer().run(ast);
}
