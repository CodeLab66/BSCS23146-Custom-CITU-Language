#pragma once

#include "ast.h"
#include <unordered_map>
#include <vector>

struct Symbol {
    int id;
    std::string name;
    DataType type;
    int scopeId;
    Location declaration;
};

struct Scope {
    int id;
    int parent;
    int depth;
};

class SymbolTable {
    struct ActiveScope {
        int id;
        std::unordered_map<std::string, int> bindings;
    };
    std::vector<Scope> scopes_;
    std::vector<Symbol> symbols_;
    std::vector<ActiveScope> active_;
public:
    SymbolTable();
    int enterScope();
    void leaveScope();
    int currentScope() const;
    int insertSymbol(const std::string& name, DataType type, Location loc);
    const Symbol& lookupSymbol(const std::string& name, Location loc) const;
    const Symbol& byId(int id) const;
    const std::vector<Symbol>& symbols() const {
        return symbols_;
    }
    const std::vector<Scope>& scopes() const {
        return scopes_;
    }

    std::string format() const;
};
