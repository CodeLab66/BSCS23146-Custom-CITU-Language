#include "code_gen.h"
#include <sstream>
#include <utility>
#include <unordered_map>
#include <unordered_set>

using namespace std;

namespace {
class Generator {
    const SymbolTable& symbols;
    vector<TAC> instructions;
    unsigned tempCount = 0;
    unsigned labelCount = 0;

    string newTemp() {
        return "%t" + to_string(++tempCount);
    }

    string newLabel() {
        return "L" + to_string(++labelCount);
    }

    string variable(int id) const {
        const auto& s = symbols.byId(id);
        return "%" + s.name + "#" + to_string(s.id);
    }

    void emit(string op, string arg1,
        string arg2, string result,
        DataType resultType = DataType::Unknown) {
        instructions.push_back({
            move(op),
            move(arg1),
            move(arg2),
            move(result),
            resultType
        });
    }

    string promoteToFloat(string operand, DataType type) {
        if (type == DataType::Float) {
            return operand;
        }
        auto temp = newTemp();
        emit("I2F", operand, "", temp, DataType::Float);
        return temp;
    }

    string expression(const AstNode& node) {
        switch (node.kind) {
            case NodeKind::Number:
            case NodeKind::FloatLiteral:
            case NodeKind::Character:
                return node.value;
            case NodeKind::Identifier:
                return variable(node.symbolId);
            case NodeKind::Unary: {
                auto arg = expression(*node.children.at(0));
                auto temp = newTemp();
                emit((node.type == DataType::Float ? "fu" : "u") + node.value, arg, "", temp, node.type);
                return temp;
            }
            case NodeKind::Binary: {
                const auto& lhs = *node.children.at(0);
                const auto& rhs = *node.children.at(1);
                bool floating = lhs.type == DataType::Float || rhs.type == DataType::Float;
                auto left = expression(lhs);
                if (floating) {
                    left = promoteToFloat(left, lhs.type);
                }
                auto right = expression(rhs);
                if (floating) {
                    right = promoteToFloat(right, rhs.type);
                }
                auto temp = newTemp();
                emit((floating ? "f" : "") + node.value, left, right, temp, node.type);
                return temp;
            }
            default:
                throw logic_error("Unexpected expression in TAC generator.");
        }
    }

    void statement(const AstNode& node) {
        switch (node.kind) {
            case NodeKind::Program:
            case NodeKind::Block:
                for (const auto& child : node.children) {
                    statement(*child);
                }
                break;
            case NodeKind::Declaration:
                emit("DECL", typeName(node.type), "", variable(node.symbolId));
                break;
            case NodeKind::Assignment: {
                const auto& expr = *node.children.at(0);
                auto value = expression(expr);
                if (node.type == DataType::Float) {
                    value = promoteToFloat(value, expr.type);
                }
                emit("=", value, "", variable(node.symbolId));
                break;
            }
            case NodeKind::While: {
                auto start = newLabel();
                auto end = newLabel();
                emit("LABEL", "", "", start);
                auto cond = expression(*node.children.at(0));
                emit("IF_FALSE", cond, "", end);
                statement(*node.children.at(1));
                emit("GOTO", "", "", start);
                emit("LABEL", "", "", end);
                break;
            }
            default:
                throw logic_error("Unexpected statement in TAC generator.");
        }
    }
public:
    explicit Generator(const SymbolTable& table) : symbols(table) {
    }

    vector<TAC> run(const AstNode& root) {
        statement(root);
        return move(instructions);
    }
};
}

vector<TAC> generateTAC(const AstNode& ast, const SymbolTable& symbols) {
    return Generator(symbols).run(ast);
}

string formatTAC(const vector<TAC>& code) {
    unordered_map<string, string> variableNames;
    unordered_set<string> usedNames;

    // Reserve loop labels before choosing display names for variables.
    for (const auto& t : code) {
        if (t.op == "LABEL") {
            usedNames.insert(t.result);
        }
    }

    // Keep normal variable names; append the symbol ID only for collisions.
    for (const auto& t : code) {
        if (t.op != "DECL" || variableNames.count(t.result)) {
            continue;
        }

        size_t separator = t.result.find('#');
        string name = t.result.substr(1, separator - 1);

        if (usedNames.count(name)) {
            name = t.result.substr(1);
        }

        variableNames[t.result] = name;
        usedNames.insert(name);
    }

    // Only change the printed names, not the underlying TAC instructions.
    auto displayName = [&](const string& operand) -> string {
        auto variable = variableNames.find(operand);
        if (variable != variableNames.end()) {
            return variable->second;
        }

        if (!operand.empty() && operand.front() == '%') {
            string temp = operand.substr(1);

            // A source variable may itself be named t1, t2, etc.
            if (usedNames.count(temp)) {
                return temp + "#temp";
            }
            return temp;
        }

        return operand;
    };

    ostringstream out;
    for (const auto& t : code) {
        string result = displayName(t.result);
        string arg1 = displayName(t.arg1);
        string arg2 = displayName(t.arg2);

        if (t.op == "DECL") {
            out << "declare " << arg1 << " " << result;
        }
        else if (t.op == "LABEL") {
            out << result << ":";
        }
        else if (t.op == "GOTO") {
            out << "goto " << result;
        }
        else if (t.op == "IF_FALSE") {
            out << "ifFalse " << arg1 << " goto " << result;
        }
        else if (t.op == "=") {
            out << result << " = " << arg1;
        }
        else if (t.op == "I2F") {
            out << result << " = I2F " << arg1;
        }
        else if (t.op == "u+" || t.op == "u-") {
            out << result << " = " << t.op[1] << arg1;
        }
        else if (t.op == "fu+" || t.op == "fu-") {
            out << result << " = " << t.op << " " << arg1;
        }
        else {
            out << result << " = " << arg1 << " " << t.op << " " << arg2;
        }
        out << '\n';
    }
    if (code.empty()) {
        out << "(No instructions)\n";
    }
    return out.str();
}
