#include "optimizer.h"
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <limits>
#include <optional>
#include <sstream>
#include <iomanip>
#include <locale>

using namespace std;

namespace {

using Integer = int64_t;

// Convert an integer or character literal into an integer.
optional<Integer> readInteger(const string& text) {
    if (text.empty())
        return nullopt;

    if (text.front() == '\'') {
        if (text.size() == 3)
            return static_cast<unsigned char>(text[1]);

        if (text.size() == 4 && text[1] == '\\') {
            switch (text[2]) {
                case 'n': return '\n';
                case 't': return '\t';
                case 'r': return '\r';
                case '0': return 0;
                case '\\': return '\\';
                case '\'': return '\'';
            }
        }

        return nullopt;
    }

    try {
        size_t used = 0;
        Integer value = stoll(text, &used, 10);

        if (used == text.size())
            return value;
    }
    catch (const exception&) {}

    return nullopt;
}


// Recognize floating-point constants.
optional<float> readFloat(const string& text) {
    if (text.empty())
        return nullopt;

    char* end = nullptr;

    float value = strtof(text.c_str(), &end);

    if (end == text.c_str() + text.size()
        && isfinite(value)) {
        return value;
    }

    return nullopt;
}


// Preserve the exact binary32 float value as text.
string floatText(float value) {
    ostringstream out;

    out.imbue(locale::classic());

    out << setprecision(
        numeric_limits<float>::max_digits10
    ) << value;

    string text = out.str();

    if (text.find_first_of(".eE") == string::npos)
        text += ".0";

    return text;
}


// Evaluate comparison operators.
template<class T>
optional<string> compare(
    const string& op, T a, T b
) {
    if (op == "==") return to_string(a == b);
    if (op == "!=") return to_string(a != b);
    if (op == "<")  return to_string(a < b);
    if (op == ">")  return to_string(a > b);
    if (op == "<=") return to_string(a <= b);
    if (op == ">=") return to_string(a >= b);

    return nullopt;
}


// Constant folding for integer expressions.
optional<string> foldInteger(const TAC& t) {

    auto a = readInteger(t.arg1);

    if (!a)
        return nullopt;

    // Unary operators.
    if (t.op == "u+")
        return to_string(*a);

    if (t.op == "u-") {
        if (*a == numeric_limits<Integer>::min())
            return nullopt;

        return to_string(-*a);
    }

    auto b = readInteger(t.arg2);

    if (!b)
        return nullopt;

    // Comparison operators.
    if (auto value = compare(t.op, *a, *b))
        return value;

    Integer result;

    // Arithmetic operators with overflow checks.
    if (t.op == "+") {
        if (__builtin_add_overflow(*a, *b, &result))
            return nullopt;
    }
    else if (t.op == "-") {
        if (__builtin_sub_overflow(*a, *b, &result))
            return nullopt;
    }
    else if (t.op == "*") {
        if (__builtin_mul_overflow(*a, *b, &result))
            return nullopt;
    }
    else if (t.op == "/") {

        if (*b == 0 ||
            (*a == numeric_limits<Integer>::min()
             && *b == -1)) {
            return nullopt;
        }

        result = *a / *b;
    }
    else {
        return nullopt;
    }

    return to_string(result);
}


// Constant folding for floating-point expressions.
optional<string> foldFloat(const TAC& t) {

    auto a = readFloat(t.arg1);

    if (!a)
        return nullopt;

    if (t.op == "fu+")
        return floatText(*a);

    if (t.op == "fu-")
        return floatText(-*a);

    auto b = readFloat(t.arg2);

    if (!b)
        return nullopt;

    // Convert f+ into +, f< into <, etc.
    string op = t.op.substr(1);

    if (auto value = compare(op, *a, *b))
        return value;

    float result;

    if (op == "+")
        result = *a + *b;

    else if (op == "-")
        result = *a - *b;

    else if (op == "*")
        result = *a * *b;

    else if (op == "/" && *b != 0.0f)
        result = *a / *b;

    else
        return nullopt;

    if (!isfinite(result))
        return nullopt;

    return floatText(result);
}


// Decide which folding algorithm to use.
optional<string> foldInstruction(const TAC& t) {

    // Only optimize compiler-generated expressions.
    if (t.result.empty()
        || t.result.front() != '%'
        || t.result.find('#') != string::npos
        || t.resultType == DataType::Unknown
        || t.op == "=") {

        return nullopt;
    }

    // Integer-to-float conversion.
    if (t.op == "I2F") {

        auto value = readInteger(t.arg1);

        if (value)
            return floatText(
                static_cast<float>(*value)
            );

        return nullopt;
    }

    // Floating-point operators start with f.
    if (!t.op.empty() && t.op.front() == 'f')
        return foldFloat(t);

    return foldInteger(t);
}

}


// Main optimization function.
vector<TAC> optimizeTAC(
    const vector<TAC>& rawTAC
) {
    vector<TAC> optimizedTAC = rawTAC;

    for (TAC& t : optimizedTAC) {

        if (auto folded = foldInstruction(t)) {

            t.op = "=";
            t.arg1 = *folded;
            t.arg2.clear();
        }
    }

    return optimizedTAC;
}