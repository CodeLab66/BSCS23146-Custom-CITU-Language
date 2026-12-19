#include "target_codegen.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <unordered_map>

using namespace std;

namespace {

struct Slot {
    string name;
    string type;
};

bool isFloatOperation(const string& op) {
    return op == "I2F" || op == "fu+" || op == "fu-" ||
           op == "f+" || op == "f-" || op == "f*" || op == "f/";
}

bool isComparison(const string& op) {
    return op == "<" || op == ">" || op == "<=" || op == ">=" ||
           op == "==" || op == "!=";
}

// Decode the character literals already validated by the lexer.
int characterValue(const string& text) {
    if (text[1] != '\\') {
        return static_cast<unsigned char>(text[1]);
    }

    switch (text[2]) {
        case 'n':
            return '\n';
        case 't':
            return '\t';
        case 'r':
            return '\r';
        case '0':
            return 0;
        case '\\':
            return '\\';
        case '\'':
            return '\'';
        default:
            throw logic_error("Invalid TAC character literal.");
    }
}

class AssemblyGenerator {
    ostringstream out;
    unordered_map<string, Slot> slots;
    vector<string> slotOrder;
    int divisionCount = 0;

    void emit(const string& instruction) {
        out << "    " << instruction << '\n';
    }

    void addSlot(const string& operand, const string& type) {
        if (slots.count(operand)) {
            return;
        }

        size_t separator = operand.find('#');
        string name;

        if (separator != string::npos) {
            // The symbol ID distinguishes variables in different scopes.
            name = "citu_v" + operand.substr(separator + 1)
                   + "_" + operand.substr(1, separator - 1);
        }
        else {
            name = ".L_citu_" + operand.substr(1);
        }

        slots.emplace(operand, Slot{name, type});
        slotOrder.push_back(operand);
    }

    // Every declaration and temporary receives its own storage location.
    void allocateStorage(const vector<TAC>& code) {
        for (const auto& t : code) {
            if (t.op == "DECL") {
                addSlot(t.result, t.arg1);
            }
            else if (!t.result.empty() && t.result.front() == '%' &&
                     t.result.find('#') == string::npos) {
                string type = "integer";

                if (t.resultType != DataType::Unknown) {
                    type = typeName(t.resultType);
                }
                else if (isFloatOperation(t.op)) {
                    type = "float";
                }
                else if (isComparison(t.op) ||
                         (t.op.front() == 'f' && isComparison(t.op.substr(1)))) {
                    type = "bool";
                }

                addSlot(t.result, type);
            }
        }
    }

    string address(const string& operand) const {
        return "[rip + " + slots.at(operand).name + "]";
    }

    string typeOf(const string& operand) const {
        auto found = slots.find(operand);

        if (found != slots.end()) {
            return found->second.type;
        }
        if (!operand.empty() && operand.front() == '\'') {
            return "char";
        }
        if (operand.find_first_of(".eE") != string::npos) {
            return "float";
        }

        return "integer";
    }

    int byteSize(const string& type) const {
        if (type == "char" || type == "bool") {
            return 1;
        }
        if (type == "int16" || type == "uint16") {
            return 2;
        }
        if (type == "int32" || type == "uint32" || type == "float") {
            return 4;
        }
        return 8;
    }

    string memorySize(const string& type) const {
        switch (byteSize(type)) {
            case 1:
                return "BYTE PTR ";
            case 2:
                return "WORD PTR ";
            case 4:
                return "DWORD PTR ";
            default:
                return "QWORD PTR ";
        }
    }

    void writeData() {
        out << ".intel_syntax noprefix\n\n.data\n";
        out << ".balign 4\n.L_citu_mxcsr: .long 0x1f80\n";

        for (const auto& operand : slotOrder) {
            const auto& slot = slots.at(operand);
            int size = byteSize(slot.type);
            string directive;

            if (size == 1) {
                directive = ".byte";
            }
            else if (size == 2) {
                directive = ".word";
            }
            else if (size == 4) {
                directive = ".long";
            }
            else {
                directive = ".quad";
            }

            out << ".balign " << size << '\n';
            if (operand.find('#') != string::npos) {
                out << ".globl " << slot.name << '\n';
            }
            out << slot.name << ": " << directive << " 0"
                << "    # " << slot.type << '\n';
        }

        out << "\n.text\n.globl citu_program\ncitu_program:\n";

        // Use normal binary32 rounding, even if the caller changed MXCSR.
        emit("sub rsp, 8");
        emit("stmxcsr DWORD PTR [rsp]");
        emit("ldmxcsr DWORD PTR [rip + .L_citu_mxcsr]");
    }

    // Load an integer/char/bool into a 64-bit register, extending its value.
    void loadInteger(const string& operand, const string& reg) {
        if (!slots.count(operand)) {
            long long value;

            if (operand.front() == '\'') {
                value = characterValue(operand);
            }
            else {
                // CITU integer literals are always decimal, including leading zeros.
                value = stoll(operand, nullptr, 10);
            }

            emit("mov " + reg + ", " + to_string(value));
            return;
        }

        string type = typeOf(operand);
        string memory = memorySize(type) + address(operand);

        if (type == "int16") {
            emit("movsx " + reg + ", " + memory);
        }
        else if (type == "int32") {
            emit("movsxd " + reg + ", " + memory);
        }
        else if (type == "uint32") {
            // Writing eax/ecx clears the upper 32 bits.
            string reg32 = reg == "rax" ? "eax" : "ecx";
            emit("mov " + reg32 + ", " + memory);
        }
        else if (type == "uint16" || type == "char" || type == "bool") {
            emit("movzx " + reg + ", " + memory);
        }
        else {
            emit("mov " + reg + ", " + memory);
        }
    }

    void loadFloat(const string& operand, const string& reg) {
        if (slots.count(operand)) {
            emit("movss " + reg + ", DWORD PTR " + address(operand));
            return;
        }

        // Load the exact IEEE 754 binary32 bit pattern of a float literal.
        float value = strtof(operand.c_str(), nullptr);
        uint32_t bits;
        memcpy(&bits, &value, sizeof(bits));
        emit("mov eax, " + to_string(bits));
        emit("movd " + reg + ", eax");
    }

    void storeInteger(const string& result) {
        string type = typeOf(result);
        string reg;

        switch (byteSize(type)) {
            case 1:
                reg = "al";
                break;
            case 2:
                reg = "ax";
                break;
            case 4:
                reg = "eax";
                break;
            default:
                reg = "rax";
                break;
        }

        emit("mov " + memorySize(type) + address(result) + ", " + reg);
    }

    void storeFloat(const string& result) {
        emit("movss DWORD PTR " + address(result) + ", xmm0");
    }

    // The semantic analyzer checks constants; variable-dependent ranges
    // are checked here before storing into a narrower declared data type.
    void checkRange(const string& type) {
        string minimum;
        string maximum;

        if (type == "int16") {
            minimum = "-32768";
            maximum = "32767";
        }
        else if (type == "int32") {
            minimum = "-2147483648";
            maximum = "2147483647";
        }
        else if (type == "uint16") {
            minimum = "0";
            maximum = "65535";
        }
        else if (type == "uint32") {
            minimum = "0";
            maximum = "4294967295";
        }
        else if (type == "char") {
            minimum = "0";
            maximum = "127";
        }
        else {
            return;
        }

        emit("cmp rax, " + minimum);
        emit("jl .L_citu_error");

        // mov permits a bound larger than a signed 32-bit immediate.
        emit("mov rcx, " + maximum);
        emit("cmp rax, rcx");
        emit("jg .L_citu_error");
    }

    void assignment(const TAC& t) {
        string type = typeOf(t.result);

        if (type == "float") {
            loadFloat(t.arg1, "xmm0");
            storeFloat(t.result);
        }
        else {
            loadInteger(t.arg1, "rax");
            checkRange(type);
            storeInteger(t.result);
        }
    }

    void integerDivision() {
        emit("test rcx, rcx");
        emit("jz .L_citu_error");

        // INT64_MIN / -1 would otherwise cause a CPU divide exception.
        string safe = ".L_citu_div_" + to_string(++divisionCount);
        emit("cmp rcx, -1");
        emit("jne " + safe);
        emit("mov rdx, -9223372036854775808");
        emit("cmp rax, rdx");
        emit("je .L_citu_error");
        out << safe << ":\n";
        emit("cqo");
        emit("idiv rcx");
    }

    void compareValues(const string& op, bool floating) {
        string condition;

        if (op == "==") {
            condition = "e";
        }
        else if (op == "!=") {
            condition = "ne";
        }
        else if (op == "<") {
            condition = floating ? "b" : "l";
        }
        else if (op == ">") {
            condition = floating ? "a" : "g";
        }
        else if (op == "<=") {
            condition = floating ? "be" : "le";
        }
        else {
            condition = floating ? "ae" : "ge";
        }

        emit("set" + condition + " al");
        emit("movzx eax, al");
    }

    void integerOperation(const TAC& t) {
        loadInteger(t.arg1, "rax");

        if (t.op == "u-") {
            emit("neg rax");
            emit("jo .L_citu_error");
        }
        else if (t.op != "u+") {
            loadInteger(t.arg2, "rcx");

            if (t.op == "+") {
                emit("add rax, rcx");
                emit("jo .L_citu_error");
            }
            else if (t.op == "-") {
                emit("sub rax, rcx");
                emit("jo .L_citu_error");
            }
            else if (t.op == "*") {
                emit("imul rax, rcx");
                emit("jo .L_citu_error");
            }
            else if (t.op == "/") {
                integerDivision();
            }
            else if (isComparison(t.op)) {
                emit("cmp rax, rcx");
                compareValues(t.op, false);
            }
            else {
                throw logic_error("Unsupported TAC opcode: " + t.op);
            }
        }

        storeInteger(t.result);
    }

    void checkFloat() {
        // An all-ones exponent means infinity or NaN.
        emit("movd eax, xmm0");
        emit("and eax, 0x7f800000");
        emit("cmp eax, 0x7f800000");
        emit("je .L_citu_error");
    }

    void floatOperation(const TAC& t) {
        loadFloat(t.arg1, "xmm0");

        if (t.op == "fu-") {
            emit("movd eax, xmm0");
            emit("xor eax, 0x80000000");
            emit("movd xmm0, eax");
        }
        else if (t.op != "fu+") {
            loadFloat(t.arg2, "xmm1");

            if (t.op == "f+") {
                emit("addss xmm0, xmm1");
            }
            else if (t.op == "f-") {
                emit("subss xmm0, xmm1");
            }
            else if (t.op == "f*") {
                emit("mulss xmm0, xmm1");
            }
            else if (t.op == "f/") {
                emit("xorps xmm2, xmm2");
                emit("ucomiss xmm1, xmm2");
                emit("je .L_citu_error");
                emit("divss xmm0, xmm1");
            }
            else if (isComparison(t.op.substr(1))) {
                emit("ucomiss xmm0, xmm1");
                compareValues(t.op.substr(1), true);
                storeInteger(t.result);
                return;
            }
            else {
                throw logic_error("Unsupported float TAC opcode: " + t.op);
            }

            checkFloat();
        }

        storeFloat(t.result);
    }

    void conditionalJump(const TAC& t) {
        if (typeOf(t.arg1) == "float") {
            loadFloat(t.arg1, "xmm0");
            emit("xorps xmm1, xmm1");
            emit("ucomiss xmm0, xmm1");
        }
        else {
            loadInteger(t.arg1, "rax");
            emit("test rax, rax");
        }

        emit("je .L_citu_" + t.result);
    }

    void translate(const TAC& t) {
        if (t.op == "DECL") {
            // Initialize every declaration when its block is entered.
            emit("mov " + memorySize(t.arg1) + address(t.result) + ", 0");
        }
        else if (t.op == "=") {
            assignment(t);
        }
        else if (t.op == "LABEL") {
            out << ".L_citu_" << t.result << ":\n";
        }
        else if (t.op == "GOTO") {
            emit("jmp .L_citu_" + t.result);
        }
        else if (t.op == "IF_FALSE") {
            conditionalJump(t);
        }
        else if (t.op == "I2F") {
            loadInteger(t.arg1, "rax");
            emit("cvtsi2ss xmm0, rax");
            storeFloat(t.result);
        }
        else if (t.op.front() == 'f') {
            floatOperation(t);
        }
        else {
            integerOperation(t);
        }
    }

public:
    string run(const vector<TAC>& code) {
        allocateStorage(code);
        writeData();

        // Comments mirror the saved, readable TAC; the actual translation
        // consumes only the original structured quadruples.
        istringstream readable(formatTAC(code));
        string line;

        for (const auto& t : code) {
            getline(readable, line);
            out << "\n    # " << line << '\n';
            translate(t);
        }

        out << '\n';
        emit("xor eax, eax");
        emit("jmp .L_citu_return");

        out << "\n.L_citu_error:\n";
        emit("mov eax, 1");

        out << "\n.L_citu_return:\n";
        emit("ldmxcsr DWORD PTR [rsp]");
        emit("add rsp, 8");
        emit("ret");

        return out.str();
    }
};

}

string generateAssembly(const vector<TAC>& code) {
    return AssemblyGenerator().run(code);
}
