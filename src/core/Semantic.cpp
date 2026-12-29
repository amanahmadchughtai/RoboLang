// STEP 3 - Semantic analyzer: checks if the program makes sense.
// Are the variables declared? Are the types right? Are the values possible?
#include "Compiler.h"
#include <algorithm>

class Semantic {
public:
    vector<Symbol> symbols;  // the symbol table

    Semantic(vector<Diagnostic>& list) : problems(list) {}

    void run(const vector<Stmt>& program) {
        checkBlock(program);
        for (const Symbol& s : symbols) {
            if (!s.used) {
                addProblem(problems, "Semantic", "W002", placeOf(s),
                           "variable '" + s.name + "' is declared but never used");
            }
        }
        stable_sort(problems.begin(), problems.end(), comesBefore);  // first line first
    }

private:
    vector<Diagnostic>& problems;
    int scope = 0;       // how many IFs we are in
    int deadBlocks = 0;  // more than 0: we are in a block that never runs

    // ---------- Instructions ----------

    void checkBlock(const vector<Stmt>& block) {
        for (const Stmt& stmt : block) checkStatement(stmt);
    }

    void checkStatement(const Stmt& stmt) {
        const string& type = stmt.token.type;
        if (type == "INT") checkDeclaration(stmt);
        if (type == "IDENTIFIER") checkAssignment(stmt);
        if (type == "MOVE") needPositive(stmt.value, "M004", "MOVE distance");
        if (type == "WAIT") needPositive(stmt.value, "M005", "WAIT time");
        if (type == "PRINT") valueOf(stmt.value);  // number or text
        if (type == "IF") checkIf(stmt);
    }

    // INT x = 5;     The name must be new.
    void checkDeclaration(const Stmt& stmt) {
        const Token& name = stmt.name;
        Value value = needInt(stmt.value, "variable '" + name.lexeme + "'");
        Symbol* old = find(name.lexeme);
        if (old != nullptr) {
            error("M002", name, "variable '" + name.lexeme + "' is already declared on line " +
                                    to_string(old->line));
            return;
        }
        symbols.push_back({name.lexeme, scope, name.line, name.column, value});
    }

    // x = 5;     The name must exist.
    void checkAssignment(const Stmt& stmt) {
        const string& name = stmt.name.lexeme;
        Value value = needInt(stmt.value, "variable '" + name + "'");
        Symbol* symbol = find(name);
        if (symbol != nullptr) symbol->value = value;
        else error("M001", stmt.name, "variable '" + name + "' is not declared; write 'INT " + name +
                                          " = value;' first");
    }

    // IF a > b THEN ... ELSE ... ENDIF
    void checkIf(const Stmt& stmt) {
        Value left = needInt(stmt.value.parts[0], "the IF condition");
        Value right = needInt(stmt.value.parts[1], "the IF condition");

        // When both values are known, we already know which block will run.
        bool known = left.known && right.known;
        bool yes = known && compare(stmt.value.token.lexeme, left.number, right.number);

        // Both blocks start with the values from before the IF.
        vector<Symbol> before = symbols;
        checkBranch(stmt.thenBlock, known && !yes);
        vector<Symbol> afterThen = symbols;
        for (size_t i = 0; i < before.size(); i++) symbols[i].value = before[i].value;
        checkBranch(stmt.elseBlock, known && yes);

        // A value is still known only when both blocks give the same value.
        for (size_t i = 0; i < before.size(); i++) {
            Value a = afterThen[i].value;
            Value& b = symbols[i].value;
            if (!a.known || a.number != b.number) b.known = false;
        }
    }

    void checkBranch(const vector<Stmt>& block, bool neverRuns) {
        scope++;
        if (neverRuns) deadBlocks++;
        checkBlock(block);
        if (neverRuns) deadBlocks--;
        for (Symbol& s : symbols) {
            if (s.scope == scope) s.open = false;  // cannot be used after the block
        }
        scope--;
    }

    // ---------- Values ----------

    // Gives the type of an expression and, when possible, its value.
    Value valueOf(const Expr& expr) {
        const Token& token = expr.token;
        if (expr.parts.empty()) {
            if (token.type == "INTEGER") return {"INT", true, token.value};
            if (token.type == "STRING") return {"STRING"};
            Symbol* symbol = find(token.lexeme);
            if (symbol == nullptr) {
                error("M001", token, "variable '" + token.lexeme + "' is not declared");
                return {"ERROR"};
            }
            symbol->used = true;
            return symbol->value;
        }

        Value left = {"INT", true, 0};  // -x is the same as 0 - x
        if (expr.parts.size() == 2) left = valueOf(expr.parts[0]);
        Value right = valueOf(expr.parts.back());
        if (left.type == "STRING" || right.type == "STRING") {
            error("M003", token, "operator '" + token.lexeme + "' needs INT values, but found a STRING");
            return {"ERROR"};
        }
        if (left.type == "ERROR" || right.type == "ERROR") return {"ERROR"};  // already reported

        // Work out the answer now, when it is possible.
        bool zeroDivision = token.type == "SLASH" && right.known && right.number == 0;
        if (!zeroDivision && (!left.known || !right.known)) return {"INT"};
        int answer = 0;
        string problem = calculate(token.lexeme, left.number, right.number, answer);
        if (problem == "") return {"INT", true, answer};
        valueError(zeroDivision ? "M006" : "M007", token, problem);
        return {"INT"};
    }

    // The expression must be a number, not a text.
    Value needInt(const Expr& expr, const string& what) {
        Value value = valueOf(expr);
        if (value.type == "STRING") {
            error("M003", expr.token, "type mismatch: " + what + " needs an INT value, but found a STRING");
        }
        value.type = "INT";
        return value;
    }

    // MOVE and WAIT need a number greater than 0.
    void needPositive(const Expr& expr, const string& code, const string& what) {
        size_t before = problems.size();
        Value value = needInt(expr, what);
        if (problems.size() != before) return;  // already reported
        if (!value.known) {
            addProblem(problems, "Semantic", "W001", expr.token,
                       what + " depends on an IF and is not known at compile time; "
                              "it will be checked when the program runs");
        } else if (value.number <= 0) {
            valueError(code, expr.token,
                       what + " must be greater than 0, but it is " + to_string(value.number));
        }
    }

    // ---------- Small helpers ----------

    // Finds a variable. Returns nullptr when it does not exist here.
    Symbol* find(const string& name) {
        for (Symbol& s : symbols) {
            if (s.open && s.name == name) return &s;
        }
        return nullptr;
    }

    static Token placeOf(const Symbol& s) {
        return {"IDENTIFIER", s.name, "", 0, s.line, s.column, static_cast<int>(s.name.size())};
    }

    static bool comesBefore(const Diagnostic& a, const Diagnostic& b) {
        return a.line != b.line ? a.line < b.line : a.column < b.column;
    }

    void error(const string& code, const Token& at, const string& message) {
        addProblem(problems, "Semantic", code, at, message);
    }

    // For a wrong value, such as a distance of 0. In a block that never runs
    // it does no harm, so there it is only a warning.
    void valueError(const string& code, const Token& at, const string& message) {
        if (deadBlocks == 0) error(code, at, message);
        else error("W003", at, message + " (this block does not run, so it is only a warning)");
    }
};

vector<Symbol> runSemantic(const vector<Stmt>& program, vector<Diagnostic>& problems) {
    Semantic semantic(problems);
    semantic.run(program);
    return semantic.symbols;
}