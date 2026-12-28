// PHASE 2 - Syntax analysis.
// The parser reads the tokens, checks the grammar and builds the syntax tree.
// Every grammar rule has its own function (this is called recursive descent).
#pragma once
#include "Ast.h"
#include "Diagnostics.h"
#include "Token.h"

#include <string>
#include <vector>

namespace robolang {

class Parser {
public:
    Parser(const std::vector<Token>& tokens, DiagnosticBag& diagnostics)
        : tokens_(tokens), diagnostics_(diagnostics) {}

    Program parse();  // use the result only when there was no syntax error

private:
    struct SyntaxError {};  // thrown to leave a wrong instruction

    // Instructions
    Block parseBlock();
    StmtPtr parseStatement();
    StmtPtr parseDeclaration();
    StmtPtr parseAssignment();
    StmtPtr parseMove();
    StmtPtr parseTurn();
    StmtPtr parseWait();
    StmtPtr parsePrint();
    StmtPtr parseIf();
    void parseIfCondition(Stmt& stmt);
    void parseValue(Stmt& stmt);  // a value and then ';'

    // Values
    Condition parseCondition();
    ExprPtr parseExpression();  // + and -
    ExprPtr parseTerm();        // * and /
    ExprPtr parseFactor();      // one number, name, text or (...)
    ExprPtr parseSimpleValue();

    // Looking at tokens
    const Token& current() const { return tokens_[index_]; }
    const Token& previous() const { return tokens_[index_ == 0 ? 0 : index_ - 1]; }
    const Token& advance() { return tokens_[index_++]; }  // gives this token, goes to the next
    bool check(TokenType type) const { return current().type == type; }
    bool match(TokenType type);  // like check(), but also goes to the next token
    const Token& expect(TokenType type, const std::string& message);  // must be this type
    void expectSemicolon();
    bool atBlockEnd() const;

    // Errors
    void report(const Token& at, const std::string& code, const std::string& message);
    [[noreturn]] void fail(const Token& at, const std::string& code, const std::string& message);
    void synchronize();  // skips to the next instruction
    void countOperator();

    // Limits, so a very strange program cannot crash the compiler
    static const int kMaxNesting = 200;     // brackets or IFs inside each other
    static const int kMaxOperators = 1000;  // operators in one instruction

    const std::vector<Token>& tokens_;
    DiagnosticBag& diagnostics_;
    std::size_t index_ = 0;  // number of the current token
    int nesting_ = 0;        // how deep we are now
    int operators_ = 0;      // operators in this instruction
};

} // namespace robolang
