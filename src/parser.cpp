#include "parser.h"
#include <utility>

using namespace std;

namespace {
using K = TokenKind;

class Parser {
    const vector<Token>& tokens;
    size_t pos = 0;

    const Token& current() const {
        if (pos >= tokens.size()) {
            throw CompileError(tokens.empty() ? Location{} : tokens.back().location, "Missing EOF token.");
        }
        return tokens[pos];
    }

    bool is(K kind) const {
        return current().kind == kind;
    }

    Token eat(K expected) {
        Token token = current();
        if (token.kind != expected) {
            throw CompileError(token.location, "Expected " + tokenName(expected) +
                               ", found " + tokenName(token.kind) + " (" + token.value + ").");
        }
        ++pos;
        return token;
    }

    void separators() {
        while (is(K::Separator)) {
            eat(K::Separator);
        }
    }

    bool expressionComparison() const {
        K k = current().kind;
        return k == K::Less || k == K::Greater || k == K::LessEqual ||
               k == K::GreaterEqual || k == K::Equal || k == K::NotEqual;
    }

    bool isType() const {
        K k = current().kind;
        return k == K::Int16 || k == K::Int32 || k == K::UInt16 ||
               k == K::UInt32 || k == K::Char || k == K::Float;
    }

    DataType parseType() {
        const Token t = current();
        eat(t.kind);
        switch (t.kind) {
            case K::Int16:
                return DataType::Int16;
            case K::Int32:
                return DataType::Int32;
            case K::UInt16:
                return DataType::UInt16;
            case K::UInt32:
                return DataType::UInt32;
            case K::Char:
                return DataType::Char;
            case K::Float:
                return DataType::Float;
            default:
                throw CompileError(t.location, "Expected a data type.");
        }
    }

    void statementList(AstNode& parent, K closing) {
        separators();
        while (!is(closing)) {
            if (is(K::End)) {
                throw CompileError(current().location,
                                   "Unexpected EOF: expected " + tokenName(closing) + ".");
            }
            parent.children.push_back(statement());
            if (is(closing)) {
                break;
            }
            if (!is(K::Separator)) {
                throw CompileError(current().location, "Expected a statement separator (newline or ';').");
            }
            separators();
        }
    }

    Ast statement() {
        if (isType()) {
            return declaration();
        }
        if (is(K::Identifier)) {
            return assignment();
        }
        if (is(K::Jabtak)) {
            return whileStatement();
        }
        if (is(K::Shro)) {
            return block();
        }
        throw CompileError(current().location,
                           "Unexpected token in statement: " + tokenName(current().kind) + ".");
    }

    Ast declaration() {
        Location start = current().location;
        DataType type = parseType();
        Token name = eat(K::Identifier);
        auto n = make_unique<AstNode>(NodeKind::Declaration, start, name.value);
        n->type = type; // explicit type syntax, not semantic checking
        return n;
    }

    Ast assignment() {
        Token name = eat(K::Identifier);
        eat(K::Madalo);
        auto node = make_unique<AstNode>(NodeKind::Assignment, name.location, name.value);
        node->children.push_back(expression());
        return node;
    }

    Ast whileStatement() {
        Token start = eat(K::Jabtak);
        eat(K::LeftParen);
        auto node = make_unique<AstNode>(NodeKind::While, start.location);
        node->children.push_back(expression());
        eat(K::RightParen);
        separators();
        node->children.push_back(block());
        return node;
    }

    Ast block() {
        Token start = eat(K::Shro);
        auto node = make_unique<AstNode>(NodeKind::Block, start.location);
        statementList(*node, K::Khtam);
        eat(K::Khtam);
        return node;
    }

    Ast binary(Token op, Ast left, Ast right) {
        auto node = make_unique<AstNode>(NodeKind::Binary, op.location, op.value);
        node->children.push_back(move(left));
        node->children.push_back(move(right));
        return node;
    }
    // Expression -> Additive ComparisonTail
    Ast expression() {
        auto node = additive();
        if (expressionComparison()) {
            Token op = eat(current().kind);
            node = binary(op, move(node), additive());
        }
        return node;
    }
    // Additive -> Term AdditiveTail; the loop creates left-associative trees.
    Ast additive() {
        auto node = term();
        while (is(K::Plus) || is(K::Minus)) {
            Token op = eat(current().kind);
            node = binary(op, move(node), term());
        }
        return node;
    }

    Ast term() {
        auto node = unary();
        while (is(K::Multiply) || is(K::Divide)) {
            Token op = eat(current().kind);
            node = binary(op, move(node), unary());
        }
        return node;
    }

    Ast unary() {
        if (is(K::Plus) || is(K::Minus)) {
            Token op = eat(current().kind);
            auto node = make_unique<AstNode>(NodeKind::Unary, op.location, op.value);
            node->children.push_back(unary());
            return node;
        }
        return factor();
    }

    Ast factor() {
        if (is(K::Identifier)) {
            Token t = eat(K::Identifier);
            return make_unique<AstNode>(NodeKind::Identifier, t.location, t.value);
        }
        if (is(K::Number)) {
            Token t = eat(K::Number);
            return make_unique<AstNode>(NodeKind::Number, t.location, t.value);
        }
        if (is(K::FloatLiteral)) {
            Token t = eat(K::FloatLiteral);
            return make_unique<AstNode>(NodeKind::FloatLiteral, t.location, t.value);
        }
        if (is(K::Character)) {
            Token t = eat(K::Character);
            return make_unique<AstNode>(NodeKind::Character, t.location, t.value);
        }
        if (is(K::LeftParen)) {
            eat(K::LeftParen);
            auto node = expression();
            eat(K::RightParen);
            return node;
        }
        throw CompileError(current().location, "Expected an expression factor, found " +
                           tokenName(current().kind) + ".");
    }
public:
    explicit Parser(const vector<Token>& input) : tokens(input) {
    }

    Ast run() {
        auto root = make_unique<AstNode>(NodeKind::Program, current().location);
        statementList(*root, K::End);
        eat(K::End);
        if (pos != tokens.size()) {
            throw CompileError(tokens[pos].location, "Tokens found after EOF.");
        }
        return root;
    }
};
}

Ast parse(const vector<Token>& tokens) {
    return Parser(tokens).run();
}
