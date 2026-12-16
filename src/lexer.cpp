#include "lexer.h"
#include <cctype>
#include <iomanip>
#include <sstream>
#include <unordered_map>

using namespace std;

namespace {
bool alpha(char c) {
    return isalpha(static_cast<unsigned char>(c)) != 0;
}

bool digit(char c) {
    return c >= '0' && c <= '9';
}

class Lexer {
    const string& source;
    size_t pos = 0;
    Location loc;
    int parenDepth = 0;
    vector<Token> tokens;

    char peek(size_t offset = 0) const {
        return pos + offset < source.size() ? source[pos + offset] : '\0';
    }

    char advance() {
        char c = source[pos++];
        if (c == '\n') {
            ++loc.line;
            loc.column = 1;
        }
        else {
            ++loc.column;
        }
        return c;
    }

    void add(TokenKind kind, const string& value, Location start) {
        tokens.push_back({kind, value, start});
    }

    void identifier(Location start) {
        static const unordered_map<string, TokenKind> keywords = {
            {"jabtak", TokenKind::Jabtak},
            {"shro", TokenKind::Shro},
            {"khtam", TokenKind::Khtam},
            {"madalo", TokenKind::Madalo},
            {"int16", TokenKind::Int16},
            {"int32", TokenKind::Int32},
            {"uint16", TokenKind::UInt16},
            {"uint32", TokenKind::UInt32},
            {"char", TokenKind::Char},
            {"float", TokenKind::Float}
        };
        string value;
        while (alpha(peek()) || digit(peek()) || peek() == '_') {
            value += advance();
        }
        auto it = keywords.find(value);
        add(it == keywords.end() ? TokenKind::Identifier : it->second, value, start);
    }

    void number(Location start) {
        string value;
        bool floating = false;
        while (digit(peek())) {
            value += advance();
        }
        if (peek() == '.') {
            floating = true;
            value += advance();
            while (digit(peek())) {
                value += advance();
            }
        }
        if (peek() == 'e' || peek() == 'E') {
            floating = true;
            value += advance();
            if (peek() == '+' || peek() == '-') {
                value += advance();
            }
            if (!digit(peek())) {
                throw CompileError(start, "Malformed floating-point exponent.");
            }
            while (digit(peek())) {
                value += advance();
            }
        }
        if (alpha(peek()) || peek() == '_') {
            throw CompileError(start, "Invalid numeric literal (identifier suffix).");
        }
        if (peek() == '.') {
            throw CompileError(start, "Malformed floating-point literal.");
        }
        add(floating ? TokenKind::FloatLiteral : TokenKind::Number, value, start);
    }

    void character(Location start) {
        const size_t begin = pos;
        advance(); // opening quote
        if (pos == source.size() || peek() == '\n' || peek() == '\r' || peek() == '\'') {
            throw CompileError(start, "Expected one character inside single quotes.");
        }
        if (peek() == '\\') {
            advance();
            char c = peek();
            if (c != 'n' && c != 't' && c != 'r' && c != '0' && c != '\\' && c != '\'') {
                throw CompileError(start, "Unsupported character escape.");
            }
            advance();
        }
        else {
            unsigned char c = static_cast<unsigned char>(peek());
            if (c < 32 || c > 126) {
                throw CompileError(start, "Only printable ASCII character literals are supported.");
            }
            advance();
        }
        if (peek() != '\'') {
            throw CompileError(start, "Character literal must contain exactly one character.");
        }
        advance();
        add(TokenKind::Character, source.substr(begin, pos - begin), start);
    }

    void op(Location start) {
        char c = advance();
        switch (c) {
            case '+':
                add(TokenKind::Plus, "+", start);
                break;
            case '-':
                add(TokenKind::Minus, "-", start);
                break;
            case '*':
                add(TokenKind::Multiply, "*", start);
                break;
            case '/':
                add(TokenKind::Divide, "/", start);
                break;
            case '(':
                ++parenDepth;
                add(TokenKind::LeftParen, "(", start);
                break;
            case ')':
                if (parenDepth > 0) {
                    --parenDepth;
                }
                add(TokenKind::RightParen, ")", start);
                break;
            case '<':
                if (peek() == '=') {
                    advance();
                    add(TokenKind::LessEqual, "<=", start);
                }
                else {
                    add(TokenKind::Less, "<", start);
                }
                break;
            case '>':
                if (peek() == '=') {
                    advance();
                    add(TokenKind::GreaterEqual, ">=", start);
                }
                else {
                    add(TokenKind::Greater, ">", start);
                }
                break;
            case '=':
                if (peek() != '=') {
                    throw CompileError(start, "Use 'madalo' for assignment or '==' for comparison.");
                }
                advance();
                add(TokenKind::Equal, "==", start);
                break;
            case '!':
                if (peek() != '=') {
                    throw CompileError(start, "Expected '!='.");
                }
                advance();
                add(TokenKind::NotEqual, "!=", start);
                break;
            default:
                throw CompileError(start, "Unknown character: " + string(1, c));
        }
    }
public:
    explicit Lexer(const string& input) : source(input) {
    }

    vector<Token> run() {
        while (pos < source.size()) {
            Location start = loc;
            char c = peek();
            if (c == ' ' || c == '\t' || c == '\r') {
                advance();
                continue;
            }
            if (c == '\n') {
                advance();
                // Line breaks inside parenthesized expressions are insignificant.
                if (parenDepth == 0) {
                    add(TokenKind::Separator, "\\n", start);
                }
                continue;
            }
            if (c == ';') {
                advance();
                add(TokenKind::Separator, ";", start);
                continue;
            }
            if (c == '/' && peek(1) == '/') {
                while (pos < source.size() && peek() != '\n') {
                    advance();
                }
                continue;
            }
            if (alpha(c) || c == '_') {
                identifier(start);
            }
            else if (digit(c) || (c == '.' && digit(peek(1)))) {
                number(start);
            }
            else if (c == '\'') {
                character(start);
            }
            else {
                op(start);
            }
        }
        // '$' is a grammar notation, never a required source character.
        add(TokenKind::End, "$", loc);
        return tokens;
    }
};
}

vector<Token> tokenize(const string& source) {
    return Lexer(source).run();
}

string tokenName(TokenKind kind) {
    switch (kind) {
        case TokenKind::End:
            return "EOF";
        case TokenKind::Separator:
            return "SEP";
        case TokenKind::Identifier:
            return "ID";
        case TokenKind::Number:
            return "NUMBER";
        case TokenKind::FloatLiteral:
            return "FLOAT_LITERAL";
        case TokenKind::Character:
            return "CHAR_LITERAL";
        case TokenKind::Jabtak:
            return "JABTAK";
        case TokenKind::Shro:
            return "SHRO";
        case TokenKind::Khtam:
            return "KHTAM";
        case TokenKind::Madalo:
            return "MADALO";
        case TokenKind::Int16:
            return "INT16";
        case TokenKind::Int32:
            return "INT32";
        case TokenKind::UInt16:
            return "UINT16";
        case TokenKind::UInt32:
            return "UINT32";
        case TokenKind::Char:
            return "CHAR";
        case TokenKind::Float:
            return "FLOAT";
        case TokenKind::Plus:
            return "PLUS";
        case TokenKind::Minus:
            return "MINUS";
        case TokenKind::Multiply:
            return "MULT";
        case TokenKind::Divide:
            return "DIV";
        case TokenKind::LeftParen:
            return "LPAREN";
        case TokenKind::RightParen:
            return "RPAREN";
        case TokenKind::Less:
            return "LT";
        case TokenKind::Greater:
            return "GT";
        case TokenKind::LessEqual:
            return "LE";
        case TokenKind::GreaterEqual:
            return "GE";
        case TokenKind::Equal:
            return "EQ";
        case TokenKind::NotEqual:
            return "NE";
    }
    throw logic_error("Unknown token kind.");
}

string formatTokens(const vector<Token>& tokens) {
    ostringstream out;
    out << left << setw(18) << "Token"
        << setw(20) << "Value" << setw(8) << "Line" << "Column\n";
    out << string(54, '-') << '\n';
    for (const auto& t : tokens) {
        ostringstream value;
        value << quoted(t.value);
        out << setw(18) << tokenName(t.kind)
            << setw(20) << value.str() << ' '
            << setw(7) << t.location.line << t.location.column << '\n';
    }
    return out.str();
}
