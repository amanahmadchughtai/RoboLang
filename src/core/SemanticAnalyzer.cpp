#include "SemanticAnalyzer.h"

#include "Arithmetic.h"

namespace robolang {

SemanticAnalyzer::SemanticAnalyzer(SymbolTable& symbols, DiagnosticBag& diagnostics)
    : symbols_(symbols), diagnostics_(diagnostics) {}

void SemanticAnalyzer::analyze(const Program& program) {
    analyzeBlock(program.statements);
    warnUnusedVariables();
    diagnostics_.sortByPosition();
}

// ---------- Instructions ----------

void SemanticAnalyzer::analyzeBlock(const Block& block) {
    for (const StmtPtr& stmt : block) analyzeStatement(*stmt);
}

void SemanticAnalyzer::analyzeStatement(const Stmt& stmt) {
    switch (stmt.kind) {
        case StmtKind::Declare: analyzeDeclaration(stmt); break;
        case StmtKind::Assign:  analyzeAssignment(stmt); break;
        case StmtKind::Move:    requirePositive(*stmt.value, "M004", "MOVE distance"); break;
        case StmtKind::Turn:    break;  // nothing to check
        case StmtKind::Wait:    requirePositive(*stmt.value, "M005", "WAIT time"); break;
        case StmtKind::Print:   analyzeExpression(*stmt.value); break;  // number or text
        case StmtKind::If:      analyzeIf(stmt); break;
    }
}

// INT x = 5;     The name must be new.
void SemanticAnalyzer::analyzeDeclaration(const Stmt& stmt) {
    KnownValue value = requireInt(*stmt.value, "variable '" + stmt.name + "'");
    if (symbols_.declare(stmt.name, stmt.nameLine, stmt.nameColumn, value)) return;

    int firstLine = symbols_.lookup(stmt.name)->line;
    nameError("M002", stmt.name, stmt.nameLine, stmt.nameColumn,
              "is already declared on line " + std::to_string(firstLine));
}

// x = 5;     The name must exist.
void SemanticAnalyzer::analyzeAssignment(const Stmt& stmt) {
    KnownValue value = requireInt(*stmt.value, "variable '" + stmt.name + "'");
    Symbol* symbol = symbols_.lookup(stmt.name);
    if (symbol != nullptr) {
        symbol->value = value;
    } else {
        nameError("M001", stmt.name, stmt.line, stmt.column,
                  "is not declared; write 'INT " + stmt.name + " = value;' first");
    }
}

// IF a > b THEN ... ELSE ... ENDIF
void SemanticAnalyzer::analyzeIf(const Stmt& stmt) {
    KnownValue left = requireInt(*stmt.condition.left, "the IF condition");
    KnownValue right = requireInt(*stmt.condition.right, "the IF condition");

    // When both values are known, we already know which block will run.
    bool known = left.known && right.known;
    bool isTrue = known && compare(stmt.condition.op, left.value, right.value);

    // Check both blocks. Each one starts with the values from before the IF.
    std::vector<KnownValue> before = symbols_.saveValues();
    std::vector<KnownValue> afterThen = analyzeBranch(stmt.thenBlock, known && !isTrue, before);
    std::vector<KnownValue> afterElse = analyzeBranch(stmt.elseBlock, known && isTrue, before);

    // A value is still known only when both blocks give the same value.
    std::vector<KnownValue> after(before.size());
    for (std::size_t i = 0; i < before.size(); i++) {
        bool bothKnown = afterThen[i].known && afterElse[i].known;
        if (bothKnown && afterThen[i].value == afterElse[i].value) after[i] = afterThen[i];
    }
    symbols_.restoreValues(after);
}

// Checks one block of an IF and returns the values at its end.
std::vector<KnownValue> SemanticAnalyzer::analyzeBranch(
    const Block& block, bool neverRuns, const std::vector<KnownValue>& startValues) {
    symbols_.restoreValues(startValues);
    symbols_.enterScope();
    if (neverRuns) deadBlocks_++;
    analyzeBlock(block);
    if (neverRuns) deadBlocks_--;
    symbols_.leaveScope();
    return symbols_.saveValues();
}

// ---------- Expressions ----------
// Each function gives back the type and, when possible, the value.
// A new Result has Type::Error and no known value.

SemanticAnalyzer::Result SemanticAnalyzer::analyzeExpression(const Expr& expr) {
    switch (expr.kind) {
        case ExprKind::Integer:  return {Type::Int, {true, expr.number}};
        case ExprKind::String:   return {Type::String, {}};
        case ExprKind::Variable: return analyzeVariable(expr);
        case ExprKind::Unary:    return analyzeUnary(expr);
        case ExprKind::Binary:   return analyzeBinary(expr);
    }
    return {};
}

SemanticAnalyzer::Result SemanticAnalyzer::analyzeVariable(const Expr& expr) {
    Symbol* symbol = symbols_.lookup(expr.text);
    if (symbol == nullptr) {
        error(expr, "M001", "variable '" + expr.text + "' is not declared");
        return {};
    }
    symbol->used = true;
    return {Type::Int, symbol->value};
}

// -x is the same as 0 - x
SemanticAnalyzer::Result SemanticAnalyzer::analyzeUnary(const Expr& expr) {
    Result inside = analyzeExpression(*expr.left);
    if (inside.type == Type::String) {
        error(expr, "M003", "operator '-' needs an INT value, but found a STRING");
        return {};
    }
    if (inside.type == Type::Error) return {};
    return {Type::Int, calculateKnown(expr, '-', {true, 0}, inside.value)};
}

// a + b
SemanticAnalyzer::Result SemanticAnalyzer::analyzeBinary(const Expr& expr) {
    Result left = analyzeExpression(*expr.left);
    Result right = analyzeExpression(*expr.right);
    if (left.type == Type::String || right.type == Type::String) {
        error(expr, "M003", std::string("operator '") + expr.op +
                                "' needs INT values, but found a STRING");
        return {};
    }
    if (left.type == Type::Error || right.type == Type::Error) return {};
    return {Type::Int, calculateKnown(expr, expr.op, left.value, right.value)};
}

// Works out the answer now, when both values are known.
KnownValue SemanticAnalyzer::calculateKnown(const Expr& at, char op, KnownValue left,
                                            KnownValue right) {
    if (op == '/' && right.known && right.value == 0) {
        valueError(at, "M006", "division by zero");
        return {};
    }
    if (!left.known || !right.known) return {};

    int answer = 0;
    if (calculate(op, left.value, right.value, answer) != ArithmeticStatus::Ok) {
        valueError(at, "M007", "the result is outside the INT range");
        return {};
    }
    return {true, answer};
}

// ---------- Checks ----------

// The expression must be a number, not a text.
KnownValue SemanticAnalyzer::requireInt(const Expr& expr, const std::string& what) {
    Result result = analyzeExpression(expr);
    if (result.type == Type::String) {
        error(expr, "M003", "type mismatch: " + what + " needs an INT value, but found a STRING");
    }
    return result.value;
}

// MOVE and WAIT need a number greater than 0.
void SemanticAnalyzer::requirePositive(const Expr& expr, const std::string& code,
                                       const std::string& what) {
    std::size_t messagesBefore = diagnostics_.items().size();
    KnownValue value = requireInt(expr, what);
    if (diagnostics_.items().size() != messagesBefore) return;  // already reported

    if (!value.known) {
        diagnostics_.warning(Phase::Semantic, "W001", expr.line, expr.column, expr.length,
                             what + " depends on an IF and is not known at compile time; "
                                    "it will be checked when the program runs");
    } else if (value.value <= 0) {
        valueError(expr, code, what + " must be greater than 0, but it is " +
                                   std::to_string(value.value));
    }
}

void SemanticAnalyzer::warnUnusedVariables() {
    for (const Symbol& symbol : symbols_.symbols()) {
        if (symbol.used) continue;
        diagnostics_.warning(Phase::Semantic, "W002", symbol.line, symbol.column,
                             static_cast<int>(symbol.name.size()),
                             "variable '" + symbol.name + "' is declared but never used");
    }
}

// ---------- Messages ----------

void SemanticAnalyzer::error(const Expr& at, const std::string& code, const std::string& message) {
    diagnostics_.error(Phase::Semantic, code, at.line, at.column, at.length, message);
}

void SemanticAnalyzer::nameError(const std::string& code, const std::string& name, int line,
                                 int column, const std::string& problem) {
    diagnostics_.error(Phase::Semantic, code, line, column, static_cast<int>(name.size()),
                       "variable '" + name + "' " + problem);
}

// For a wrong value, such as a distance of 0. In a block that never runs it
// does no harm, so there it is only a warning.
void SemanticAnalyzer::valueError(const Expr& at, const std::string& code,
                                  const std::string& message) {
    if (deadBlocks_ == 0) {
        error(at, code, message);
    } else {
        diagnostics_.warning(Phase::Semantic, "W003", at.line, at.column, at.length,
                             message + " (this block does not run, so it is only a warning)");
    }
}

} // namespace robolang
