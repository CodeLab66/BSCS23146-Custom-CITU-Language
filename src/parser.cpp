#include "parser.h"
#include "symbol_table.h"
#include "code_gen.h" 
#include <iostream>
#include <cstdlib>

// Global variables for Parser
int tokenPos = 0;
Token currentToken;
vector<Token> allTokens;

void getNextToken() {
    if (tokenPos < allTokens.size()) {
        currentToken = allTokens[tokenPos];
        tokenPos++;
    }
}

void error(string msg) {
    cout << "Semantic/Parser Error: " << msg << " at line " << currentToken.line << endl;
    exit(1);
}

void eat(string type) {
    if (currentToken.type == type) {
        getNextToken();
    } else {
        error("Expected " + type + " but got " + currentToken.type);
    }
}

// Forward declarations (Expressions now return string for TAC)
void program(); void st(); void ws(); void cst(); void slist();
void ds(); void as_stmt();
string ex(); string ex_prime(string left);
string t(); string t_prime(string left);
string f();

void program() {
    while (currentToken.type != "EOF") { st(); }
}

void st() {
    if (currentToken.type == "JABTAK") ws();
    else if (currentToken.type == "SHRO") cst();
    else if (currentToken.type == "ID") as_stmt();
    else if (currentToken.type == "INT16" || currentToken.type == "INT32" ||
             currentToken.type == "UINT16" || currentToken.type == "UINT32" ||
             currentToken.type == "CHAR") ds();
    else error("Unexpected token in statement: " + currentToken.type);
}

void ws() {
    string L_start = newLabel();
    string L_body = newLabel();
    string L_end = newLabel();

    emit(L_start + ":");
    eat("JABTAK");
    eat("LPAREN");

    string condition = ex(); // Evaluate condition

    emit("if " + condition + " != 0 goto " + L_body);
    emit("goto " + L_end);

    emit(L_body + ":");
    eat("RPAREN");
    cst();
    
    emit("goto " + L_start); // Jump back to start
    emit(L_end + ":");       // End label
}

void cst() {
    eat("SHRO");
    currentScope++;
    slist();
    currentScope--;
    eat("KHTAM");
}

void slist() {
    while (currentToken.type == "JABTAK" || currentToken.type == "SHRO" ||
           currentToken.type == "ID" || currentToken.type == "INT16" ||
           currentToken.type == "INT32" || currentToken.type == "UINT16" ||
           currentToken.type == "UINT32" || currentToken.type == "CHAR") {
        st();
    }
}

void ds() {
    string varType = currentToken.value;
    eat(currentToken.type);
    string varName = currentToken.value;
    eat("ID");
    insertSymbol(varName, varType);
}

void as_stmt() {
    string varName = currentToken.value;
    eat("ID");

    if (lookupSymbol(varName) == "UNDEFINED") {
        error("Variable '" + varName + "' is not declared.");
    }

    eat("MELADO");
    
    string result = ex();
    emit(varName + " = " + result);
}


string ex() {
    string left = t();
    return ex_prime(left);
}

string ex_prime(string left) {
    if (currentToken.type == "PLUS") {
        eat("PLUS");
        string right = t();
        string res = newTemp();
        emit(res + " = " + left + " + " + right);
        return ex_prime(res);
    } else if (currentToken.type == "MINUS") {
        eat("MINUS");
        string right = t();
        string res = newTemp();
        emit(res + " = " + left + " - " + right);
        return ex_prime(res);
    }
    return left;
}

string t() {
    string left = f();
    return t_prime(left);
}

string t_prime(string left) {
    if (currentToken.type == "MULT") {
        eat("MULT");
        string right = f();
        string res = newTemp();
        emit(res + " = " + left + " * " + right);
        return t_prime(res);
    } else if (currentToken.type == "DIV") {
        eat("DIV");
        string right = f();
        string res = newTemp();
        emit(res + " = " + left + " / " + right);
        return t_prime(res);
    }
    return left;
}

string f() {
    if (currentToken.type == "ID") {
        string varName = currentToken.value;
        if (lookupSymbol(varName) == "UNDEFINED") {
            error("Variable '" + varName + "' is not declared.");
        }
        eat("ID");
        return varName;
    } else if (currentToken.type == "LT") {
        string val = currentToken.value;
        eat("LT");
        return val;
    } else if (currentToken.type == "LPAREN") {
        eat("LPAREN");
        string res = ex();
        eat("RPAREN");
        return res;
    } else {
        error("Unexpected token in factor: " + currentToken.type);
        return "";
    }
}

void parse(vector<Token> tokens) {
    allTokens = tokens;
    tokenPos = 0;
    getNextToken();
    program();
}