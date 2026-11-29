#include "parser.h"
#include "symbol_table.h"
#include "code_gen.h"
#include <iostream>
#include <cstdlib>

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
    cout << "Error: " << msg << " at line " << currentToken.line << endl;
    exit(1);
}

void eat(string type) {
    if (currentToken.type == type) getNextToken();
    else error("Expected " + type + " but got " + currentToken.type);
}

void program(); void st(); void ws(); void cst(); void slist(); 
void ds(); void as_stmt(); 
string ex(); string ex_prime(string left);
string t(); string t_prime(string left);
string f();

void program() { while (currentToken.type != "EOF") st(); }

void st() {
    if (currentToken.type == "JABTAK") ws();
    else if (currentToken.type == "SHRO") cst();
    else if (currentToken.type == "ID") as_stmt();
    else if (currentToken.type == "INT16" || currentToken.type == "INT32" ||
             currentToken.type == "UINT16" || currentToken.type == "UINT32" ||
             currentToken.type == "CHAR") ds();
    else error("Unexpected token in statement: " + currentToken.type);
}

void ws() { eat("JABTAK"); eat("LPAREN"); ex(); eat("RPAREN"); cst(); }
void cst() { eat("SHRO"); currentScope++; slist(); currentScope--; eat("KHTAM"); }

void slist() {
    while (currentToken.type == "JABTAK" || currentToken.type == "SHRO" ||
           currentToken.type == "ID" || currentToken.type == "INT16" ||
           currentToken.type == "INT32" || currentToken.type == "UINT16" ||
           currentToken.type == "UINT32" || currentToken.type == "CHAR") {
        st();
    }
}

void ds() { 
    string varType = currentToken.value; eat(currentToken.type); 
    string varName = currentToken.value; eat("ID"); 
    insertSymbol(varName, varType); 
}

void as_stmt() { 
    string varName = currentToken.value; eat("ID"); 
    if (lookupSymbol(varName) == "UNDEFINED") error("Variable '" + varName + "' not declared.");
    eat("MELADO"); 
    
    string val = ex(); 
    emit(varName, "=", val, "");
}


string ex() { 
    string left = t(); 
    return ex_prime(left); 
}

string ex_prime(string left) {
    if (currentToken.type == "PLUS") { 
        eat("PLUS"); string right = t(); 
        string res = newTemp(); emit(res, "+", left, right); 
        return ex_prime(res); 
    }
    else if (currentToken.type == "MINUS") { 
        eat("MINUS"); string right = t(); 
        string res = newTemp(); emit(res, "-", left, right); 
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
        eat("MULT"); string right = f(); 
        string res = newTemp(); emit(res, "*", left, right); 
        return t_prime(res); 
    }
    else if (currentToken.type == "DIV") { 
        eat("DIV"); string right = f(); 
        string res = newTemp(); emit(res, "/", left, right); 
        return t_prime(res); 
    }
    return left;
}

string f() {
    if (currentToken.type == "ID") { 
        string v = currentToken.value; eat("ID"); 
        if (lookupSymbol(v) == "UNDEFINED") error("Variable '" + v + "' not declared.");
        return v; 
    }
    else if (currentToken.type == "LT") { 
        string v = currentToken.value; eat("LT"); return v; 
    }
    else if (currentToken.type == "LPAREN") { 
        eat("LPAREN"); string v = ex(); eat("RPAREN"); return v; 
    }
    error("Unexpected token in factor: " + currentToken.type);
    return "";
}

void parse(vector<Token> tokens) {
    allTokens = tokens; tokenPos = 0; getNextToken(); program();
}