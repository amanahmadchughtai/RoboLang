// PHASE 3 - Semantic analysis.
// The grammar is correct now. This phase checks if the program makes sense:
// are the variables declared, are the types right, are the values possible?
#pragma once
#include "Ast.h"
#include "Diagnostics.h"
#include "SymbolTable.h"

#include <string>
#include <vector>

namespace robolang {

class SemanticAnalyzer {
public:
    SemanticAnalyzer(SymbolTable& symbols, DiagnosticBag& diagnostics);
    void analyze(const Program& program);

private:
    // Type::Error means: this part is wrong and was already reported.
    // It stops one mistake from giving many messages.
    enum class Type { Int, String, Error };

    // What we know about an expression: its type and perhaps its value.
    struct Result {
        Type type = Type::Error;
        KnownValue value;
    };

    // Instructions
    void analyzeBlock(const Block& block);
    void analyzeStatement(const Stmt& stmt);
    void analyzeDeclaration(const Stmt& stmt);
    void analyzeAssignment(const Stmt& stmt);
    void analyzeIf(const Stmt& stmt);
    std::vector<KnownValue> analyzeBranch(const Block& block, bool neverRuns,
                                          const std::vector<KnownValue>& startValues);

    // Expressions
    Result analyzeExpression(const Expr& expr);
    Result analyzeVariable(const Expr& expr);
    Result analyzeUnary(const Expr& expr);
    Result analyzeBinary(const Expr& expr);
    KnownValue calculateKnown(const Expr& at, char op, KnownValue left, KnownValue right);

    // Checks
    KnownValue requireInt(const Expr& expr, const std::string& what);
    void requirePositive(const Expr& expr, const std::string& code, const std::string& what);
    void warnUnusedVariables();

    // Messages
    void error(const Expr& at, const std::string& code, const std::string& message);
    void nameError(const std::string& code, const std::string& name, int line, int column,
                   const std::string& problem);
    void valueError(const Expr& at, const std::string& code, const std::string& message);

    SymbolTable& symbols_;
    DiagnosticBag& diagnostics_;
    int deadBlocks_ = 0;  // more than 0: we are in a block that never runs
};

} // namespace robolang
