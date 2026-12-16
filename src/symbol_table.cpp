#include "symbol_table.h"
#include <sstream>
#include <iomanip>

using namespace std;

SymbolTable::SymbolTable() {
    enterScope();
}

int SymbolTable::enterScope() {
    const int id = static_cast<int>(scopes_.size());
    int parent = active_.empty() ? -1 : active_.back().id;
    scopes_.push_back({id, parent, static_cast<int>(active_.size())});
    active_.push_back({id, {}});
    return id;
}

void SymbolTable::leaveScope() {
    if (active_.size() <= 1) {
        throw logic_error("Cannot leave global scope.");
    }
    active_.pop_back(); // closed scope no longer participates in name lookup
}

int SymbolTable::currentScope() const {
    return active_.back().id;
}

int SymbolTable::insertSymbol(const string& name, DataType type, Location loc) {
    auto& bindings = active_.back().bindings;
    if (bindings.count(name)) {
        throw CompileError(loc, "Redeclaration of '" + name + "' in the same scope.");
    }
    int id = static_cast<int>(symbols_.size());
    symbols_.push_back({id, name, type, currentScope(), loc});
    bindings.emplace(name, id);
    return id;
}

const Symbol& SymbolTable::lookupSymbol(const string& name, Location loc) const {
    for (auto it = active_.rbegin(); it != active_.rend(); ++it) {
        auto found = it->bindings.find(name);
        if (found != it->bindings.end()) {
            return byId(found->second);
        }
    }
    throw CompileError(loc, "Undeclared or out-of-scope variable '" + name + "'.");
}

const Symbol& SymbolTable::byId(int id) const {
    return symbols_.at(static_cast<size_t>(id));
}

string SymbolTable::format() const {
    ostringstream out;
    // Each declaration has a unique ID, even when its name is shadowed.
    out << left << setw(5) << "ID" << setw(18) << "Name"
        << setw(10) << "Type" << setw(9) << "Scope"
        << setw(9) << "Parent" << setw(8) << "Line" << "Column\n";
    out << string(65, '-') << '\n';
    for (const auto& s : symbols_) {
        const auto& scope = scopes_.at(static_cast<size_t>(s.scopeId));
        out << setw(5) << s.id << setw(18) << s.name
            << setw(10) << typeName(s.type) << setw(9) << s.scopeId
            << setw(9) << (scope.parent < 0 ? "-" : to_string(scope.parent))
            << setw(8) << s.declaration.line << s.declaration.column << '\n';
    }
    return out.str();
}
