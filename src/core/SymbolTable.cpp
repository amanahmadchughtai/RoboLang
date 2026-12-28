#include "SymbolTable.h"

namespace robolang {

SymbolTable::SymbolTable() {
    enterScope();  // scope 0: the whole program
}

void SymbolTable::enterScope() {
    std::map<std::string, std::size_t> emptyScope;
    scopes_.push_back(emptyScope);
}

void SymbolTable::leaveScope() {
    scopes_.pop_back();  // the names of this scope cannot be used any more
}

bool SymbolTable::declare(const std::string& name, int line, int column, KnownValue value) {
    if (lookup(name) != nullptr) return false;

    Symbol symbol;
    symbol.name = name;
    symbol.type = "INT";
    symbol.scope = static_cast<int>(scopes_.size()) - 1;
    symbol.line = line;
    symbol.column = column;
    symbol.value = value;

    scopes_.back()[name] = symbols_.size();  // the place it gets in the list
    symbols_.push_back(symbol);
    return true;
}

Symbol* SymbolTable::lookup(const std::string& name) {
    // Look in the newest scope first, then in the older ones.
    for (std::size_t i = scopes_.size(); i > 0; i--) {
        auto found = scopes_[i - 1].find(name);
        if (found != scopes_[i - 1].end()) return &symbols_[found->second];
    }
    return nullptr;
}

std::vector<KnownValue> SymbolTable::saveValues() const {
    std::vector<KnownValue> values;
    for (const Symbol& symbol : symbols_) values.push_back(symbol.value);
    return values;
}

void SymbolTable::restoreValues(const std::vector<KnownValue>& values) {
    for (std::size_t i = 0; i < values.size(); i++) {
        symbols_[i].value = values[i];
    }
}

} // namespace robolang
