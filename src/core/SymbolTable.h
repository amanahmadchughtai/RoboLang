// The symbol table remembers every variable of the program.
#pragma once
#include <map>
#include <string>
#include <vector>

namespace robolang {

// A value that the compiler may know before the program runs.
// After "INT x = 5;" the value of x is known: it is 5.
struct KnownValue {
    bool known = false;
    int value = 0;
};

struct Symbol {
    std::string name;
    std::string type;   // always "INT" in RoboLang
    int scope = 0;      // 0 = whole program, 1 or more = inside an IF
    int line = 0;       // where it was declared
    int column = 0;
    KnownValue value;
    bool used = false;  // false gives the warning "never used"
};

class SymbolTable {
public:
    SymbolTable();

    void enterScope();  // called when an IF block starts
    void leaveScope();  // called when an IF block ends

    // Adds a new variable. Returns false when the name is already taken.
    bool declare(const std::string& name, int line, int column, KnownValue value);

    // Finds a variable. Returns nullptr when it does not exist here.
    Symbol* lookup(const std::string& name);

    // All variables of the program, in the order they were declared.
    const std::vector<Symbol>& symbols() const { return symbols_; }

    // Used around an IF: both blocks must start with the same values.
    std::vector<KnownValue> saveValues() const;
    void restoreValues(const std::vector<KnownValue>& values);

private:
    std::vector<Symbol> symbols_;

    // One map for every open scope. The last one is the scope we are in.
    // The map gives the place of a name in symbols_.
    std::vector<std::map<std::string, std::size_t>> scopes_;
};

} // namespace robolang
