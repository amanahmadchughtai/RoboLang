#include "Parser.h"

namespace robolang {

// The name of a token for an error message.
static std::string describe(const Token& token) {
    if (token.type == TokenType::EndOfFile) return "end of file";
    return "'" + token.lexeme + "'";
}

static bool startsStatement(TokenType type) {
    return type == TokenType::Int || type == TokenType::Move || type == TokenType::Turn ||
           type == TokenType::Wait || type == TokenType::Print || type == TokenType::If;
}

// ---------- Making parts of the tree ----------

static StmtPtr makeStmt(StmtKind kind, const Token& token) {
    StmtPtr stmt = std::make_unique<Stmt>();
    stmt->kind = kind;
    stmt->line = token.line;
    stmt->column = token.column;
    return stmt;
}

static ExprPtr makeExpr(ExprKind kind, const Token& token) {
    ExprPtr expr = std::make_unique<Expr>();
    expr->kind = kind;
    expr->line = token.line;
    expr->column = token.column;
    expr->length = token.length;
    return expr;
}

// left + right. std::move gives both parts to the new expression.
static ExprPtr makeBinary(const Token& op, ExprPtr left, ExprPtr right) {
    ExprPtr expr = makeExpr(ExprKind::Binary, op);
    expr->op = op.lexeme[0];
    expr->left = std::move(left);
    expr->right = std::move(right);
    return expr;
}

// ---------- Program and instructions ----------

// program -> START block STOP
Program Parser::parse() {
    Program program;
    if (!match(TokenType::Start)) {
        report(current(), "S003",
               "a program must begin with START, but found " + describe(current()));
    }
    program.statements = parseBlock();

    // An ELSE or ENDIF here has no IF. Report it and check the rest.
    while (check(TokenType::Else) || check(TokenType::EndIf)) {
        report(current(), "S006", describe(current()) + " has no matching IF");
        advance();
        parseBlock();
    }

    if (!match(TokenType::Stop)) {
        report(current(), "S004", "a program must end with STOP");
    } else if (!check(TokenType::EndOfFile)) {
        report(current(), "S005", "unexpected " + describe(current()) +
                                      " after STOP; nothing may follow the end of the program");
    }
    return program;
}

// block -> zero or more statements
Block Parser::parseBlock() {
    Block block;
    while (!atBlockEnd()) {
        std::size_t startIndex = index_;
        int startNesting = nesting_;
        operators_ = 0;
        try {
            block.push_back(parseStatement());
        } catch (const SyntaxError&) {
            // This instruction is wrong. Skip it and go on with the next one.
            nesting_ = startNesting;
            if (index_ == startIndex) advance();
            synchronize();
        }
    }
    return block;
}

// The first token tells us which instruction this is.
StmtPtr Parser::parseStatement() {
    switch (current().type) {
        case TokenType::Int:        return parseDeclaration();
        case TokenType::Identifier: return parseAssignment();
        case TokenType::Move:       return parseMove();
        case TokenType::Turn:       return parseTurn();
        case TokenType::Wait:       return parseWait();
        case TokenType::Print:      return parsePrint();
        case TokenType::If:         return parseIf();
        default: break;
    }
    fail(current(), "S006", "expected a statement, but found " + describe(current()));
}

// Most instructions end with a value and ';'
void Parser::parseValue(Stmt& stmt) {
    stmt.value = parseExpression();
    expectSemicolon();
}

// declaration -> INT name = expression ;
StmtPtr Parser::parseDeclaration() {
    const Token& keyword = advance();
    StmtPtr stmt = makeStmt(StmtKind::Declare, keyword);

    if (isKeyword(current().type) && current().line == keyword.line) {  // INT MOVE = 5;
        const Token& word = advance();
        fail(word, "S001", describe(word) + " is a reserved keyword and cannot be a variable name");
    }

    const Token& name = expect(TokenType::Identifier, "expected a variable name after INT");
    stmt->name = name.lexeme;
    stmt->nameLine = name.line;
    stmt->nameColumn = name.column;
    expect(TokenType::Assign, "expected '=' after variable '" + name.lexeme + "'");
    parseValue(*stmt);
    return stmt;
}

// assignment -> name = expression ;
StmtPtr Parser::parseAssignment() {
    const Token& name = advance();
    if (!match(TokenType::Assign)) {
        std::string help = "'; an assignment needs '=' after the variable name";
        std::string keyword = keywordSuggestion(name.lexeme);  // "move" gives "MOVE"
        if (keyword != "") {
            help = "'; did you mean '" + keyword + "'? Keywords are written in capital letters";
        }
        fail(name, "S006", "unknown instruction '" + name.lexeme + help);
    }
    StmtPtr stmt = makeStmt(StmtKind::Assign, name);
    stmt->name = name.lexeme;
    parseValue(*stmt);
    return stmt;
}

// move -> MOVE ( FORWARD | BACKWARD ) expression ;
StmtPtr Parser::parseMove() {
    StmtPtr stmt = makeStmt(StmtKind::Move, advance());
    if (match(TokenType::Backward)) stmt->forward = false;
    else expect(TokenType::Forward, "expected FORWARD or BACKWARD after MOVE");
    parseValue(*stmt);
    return stmt;
}

// turn -> TURN ( LEFT | RIGHT ) ;
StmtPtr Parser::parseTurn() {
    StmtPtr stmt = makeStmt(StmtKind::Turn, advance());
    if (match(TokenType::Right)) stmt->left = false;
    else expect(TokenType::Left, "expected LEFT or RIGHT after TURN");
    expectSemicolon();
    return stmt;
}

// wait -> WAIT expression ;
StmtPtr Parser::parseWait() {
    StmtPtr stmt = makeStmt(StmtKind::Wait, advance());
    parseValue(*stmt);
    return stmt;
}

// print -> PRINT expression ;
StmtPtr Parser::parsePrint() {
    StmtPtr stmt = makeStmt(StmtKind::Print, advance());
    parseValue(*stmt);
    return stmt;
}

// if -> IF condition THEN block ( ELSE block )? ENDIF
StmtPtr Parser::parseIf() {
    const Token& keyword = advance();
    StmtPtr stmt = makeStmt(StmtKind::If, keyword);
    nesting_++;
    if (nesting_ > kMaxNesting) fail(keyword, "S008", "IF statements are nested too deeply");

    parseIfCondition(*stmt);
    stmt->thenBlock = parseBlock();
    if (match(TokenType::Else)) {
        stmt->hasElse = true;
        stmt->elseBlock = parseBlock();
    }

    if (!match(TokenType::EndIf)) {
        report(current(), "S007", "expected ENDIF to close the IF on line " +
                                      std::to_string(keyword.line) + ", but found " +
                                      describe(current()));
        if (check(TokenType::Else)) throw SyntaxError{};  // a second ELSE
    }
    nesting_--;
    return stmt;
}

// Reads the condition and THEN. After an error it skips to THEN.
void Parser::parseIfCondition(Stmt& stmt) {
    int startNesting = nesting_;
    try {
        stmt.condition = parseCondition();
        expect(TokenType::Then, "expected THEN after the IF condition");
    } catch (const SyntaxError&) {
        nesting_ = startNesting;
        while (!atBlockEnd() && !startsStatement(current().type) && !check(TokenType::Then)) {
            advance();
        }
        match(TokenType::Then);
    }
}

// ---------- Values ----------

// condition -> expression ( == | != | < | <= | > | >= ) expression
Condition Parser::parseCondition() {
    Condition condition;
    condition.left = parseExpression();
    if (!isComparison(current().type)) {
        fail(current(), "S001", "expected a comparison operator (== != < <= > >=), but found " +
                                    describe(current()));
    }
    const Token& op = advance();
    condition.op = op.lexeme;
    condition.line = op.line;
    condition.column = op.column;
    condition.right = parseExpression();
    return condition;
}

// expression -> term ( ( + | - ) term )*
// parseTerm() does * and / first, so 2 + 3 * 4 gives 14.
ExprPtr Parser::parseExpression() {
    ExprPtr left = parseTerm();
    while (check(TokenType::Plus) || check(TokenType::Minus)) {
        countOperator();
        const Token& op = advance();
        left = makeBinary(op, std::move(left), parseTerm());
    }
    return left;
}

// term -> factor ( ( * | / ) factor )*
ExprPtr Parser::parseTerm() {
    ExprPtr left = parseFactor();
    while (check(TokenType::Star) || check(TokenType::Slash)) {
        countOperator();
        const Token& op = advance();
        left = makeBinary(op, std::move(left), parseFactor());
    }
    return left;
}

// factor -> number | text | name | - factor | ( expression )
// This function counts how deep we are. parseSimpleValue() does the work.
ExprPtr Parser::parseFactor() {
    nesting_++;
    if (nesting_ > kMaxNesting) fail(current(), "S008", "expression is nested too deeply");
    ExprPtr value = parseSimpleValue();
    nesting_--;
    return value;
}

ExprPtr Parser::parseSimpleValue() {
    const Token& token = current();
    ExprPtr expr;
    if (match(TokenType::Integer)) {
        expr = makeExpr(ExprKind::Integer, token);
        expr->number = token.value;
    } else if (match(TokenType::String)) {
        expr = makeExpr(ExprKind::String, token);
        expr->text = token.text;
    } else if (match(TokenType::Identifier)) {
        expr = makeExpr(ExprKind::Variable, token);
        expr->text = token.lexeme;
    } else if (match(TokenType::Minus)) {
        expr = makeExpr(ExprKind::Unary, token);
        expr->left = parseFactor();
    } else if (match(TokenType::LeftParen)) {
        expr = parseExpression();
        expect(TokenType::RightParen, "expected ')' to close '('");
    } else {
        fail(token, "S001", "expected a value, but found " + describe(token));
    }
    return expr;
}

// ---------- Looking at tokens ----------

bool Parser::match(TokenType type) {
    if (!check(type)) return false;
    advance();
    return true;
}

const Token& Parser::expect(TokenType type, const std::string& message) {
    if (!check(type)) {
        fail(current(), "S001", message + ", but found " + describe(current()));
    }
    return advance();
}

void Parser::expectSemicolon() {
    if (match(TokenType::Semicolon)) return;

    // The ';' belongs just after the previous token, so show the error there.
    const Token& before = previous();
    diagnostics_.error(Phase::Syntax, "S002", before.line, before.column + before.length, 1,
                       "missing ';' after " + describe(before));

    // Go on when the next instruction starts here. Only the ';' was forgotten.
    bool nextStarts = startsStatement(current().type) || atBlockEnd() ||
                      current().line > before.line;
    if (!nextStarts) throw SyntaxError{};
}

bool Parser::atBlockEnd() const {
    return check(TokenType::Stop) || check(TokenType::EndIf) || check(TokenType::Else) ||
           check(TokenType::EndOfFile);
}

// ---------- Errors ----------

// Saves an error and goes on.
void Parser::report(const Token& at, const std::string& code, const std::string& message) {
    int length = (at.length > 0) ? at.length : 1;
    diagnostics_.error(Phase::Syntax, code, at.line, at.column, length, message);
}

// Saves an error and leaves this instruction.
void Parser::fail(const Token& at, const std::string& code, const std::string& message) {
    report(at, code, message);
    throw SyntaxError{};
}

// Skips the rest of a wrong instruction, so later errors are found too.
void Parser::synchronize() {
    while (!atBlockEnd() && !startsStatement(current().type)) {
        if (match(TokenType::Semicolon)) return;
        advance();
    }
}

void Parser::countOperator() {
    operators_++;
    if (operators_ > kMaxOperators) {
        fail(current(), "S008", "expression is too long; split it into several statements");
    }
}

} // namespace robolang
