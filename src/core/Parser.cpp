// STEP 2 - Parser: checks the grammar and joins the tokens into a syntax tree.
#include "Compiler.h"

// Limits, so a very strange program cannot crash the compiler.
static const int MAX_NESTING = 200;     // brackets or IFs inside each other
static const int MAX_OPERATORS = 1000;  // operators in one instruction

class Parser {
public:
    Parser(const vector<Token>& list, vector<Diagnostic>& errors) : tokens(list), problems(errors) {}

    // program -> START block STOP
    vector<Stmt> run() {
        if (!match("START")) {
            report(current(), "S003", "a program must begin with START, but found " + found());
        }
        vector<Stmt> program = readBlock();

        // An ELSE or ENDIF here has no IF. Report it and check the rest.
        while (see("ELSE") || see("ENDIF")) {
            report(current(), "S006", found() + " has no matching IF");
            next();
            readBlock();
        }

        if (!match("STOP")) {
            report(current(), "S004", "a program must end with STOP");
        } else if (!see("END_OF_FILE")) {
            report(current(), "S005", "unexpected " + found() +
                                          " after STOP; nothing may follow the end of the program");
        }
        return program;
    }

private:
    struct SyntaxError {};  // thrown to leave a wrong instruction

    const vector<Token>& tokens;
    vector<Diagnostic>& problems;
    size_t index = 0;   // number of the current token
    int nesting = 0;    // how deep we are now
    int operators = 0;  // operators in this instruction

    // ---------- Instructions ----------

    // block -> zero or more instructions
    vector<Stmt> readBlock() {
        vector<Stmt> block;
        while (!atBlockEnd()) {
            size_t startIndex = index;
            int startNesting = nesting;
            operators = 0;
            try {
                block.push_back(readStatement());
            } catch (SyntaxError) {
                // This instruction is wrong. Skip it and go on with the next one.
                nesting = startNesting;
                if (index == startIndex) next();
                skipStatement();
            }
        }
        return block;
    }

    // The first token tells us which instruction this is.
    Stmt readStatement() {
        if (see("INT")) return readDeclaration();
        if (see("IDENTIFIER")) return readAssignment();
        if (see("IF")) return readIf();
        if (!atStatementStart()) fail("S006", "expected a statement, but found " + found());

        Stmt stmt;
        stmt.token = next();  // MOVE, TURN, WAIT or PRINT
        if (stmt.token.type == "MOVE") stmt.direction = readDirection("FORWARD", "BACKWARD", "MOVE");
        if (stmt.token.type == "TURN") stmt.direction = readDirection("LEFT", "RIGHT", "TURN");
        if (stmt.token.type != "TURN") stmt.value = readExpression();
        needSemicolon();
        return stmt;
    }

    string readDirection(const string& first, const string& second, const string& word) {
        if (match(first)) return first;
        need(second, "expected " + first + " or " + second + " after " + word);
        return second;
    }

    // INT name = expression ;
    Stmt readDeclaration() {
        Stmt stmt;
        stmt.token = next();
        if (isKeyword(current().type) && current().line == stmt.token.line) {  // INT MOVE = 5;
            Token word = next();
            report(word, "S001",
                   "'" + word.lexeme + "' is a reserved keyword and cannot be a variable name");
            throw SyntaxError();
        }
        stmt.name = need("IDENTIFIER", "expected a variable name after INT");
        need("ASSIGN", "expected '=' after variable '" + stmt.name.lexeme + "'");
        stmt.value = readExpression();
        needSemicolon();
        return stmt;
    }

    // name = expression ;
    Stmt readAssignment() {
        Stmt stmt;
        stmt.token = stmt.name = next();
        if (!match("ASSIGN")) unknownInstruction(stmt.name);
        stmt.value = readExpression();
        needSemicolon();
        return stmt;
    }

    // IF condition THEN block ( ELSE block )? ENDIF
    Stmt readIf() {
        nesting++;
        if (nesting > MAX_NESTING) fail("S008", "IF statements are nested too deeply");
        Stmt stmt;
        stmt.token = next();
        readCondition(stmt);
        stmt.thenBlock = readBlock();
        if (match("ELSE")) {
            stmt.hasElse = true;
            stmt.elseBlock = readBlock();
        }
        if (!match("ENDIF")) {
            report(current(), "S007", "expected ENDIF to close the IF on line " +
                                          to_string(stmt.token.line) + ", but found " + found());
            if (see("ELSE")) throw SyntaxError();  // a second ELSE
        }
        nesting--;
        return stmt;
    }

    // condition -> expression ( == | != | < | <= | > | >= ) expression, and then THEN
    void readCondition(Stmt& stmt) {
        int startNesting = nesting;
        try {
            Expr left = readExpression();
            if (!see("EQUAL") && !see("NOT_EQUAL") && !see("LESS") && !see("LESS_EQUAL") &&
                !see("GREATER") && !see("GREATER_EQUAL")) {
                fail("S001", "expected a comparison operator (== != < <= > >=), but found " + found());
            }
            Token op = next();
            stmt.value = {op, {left, readExpression()}};
            need("THEN", "expected THEN after the IF condition");
        } catch (SyntaxError) {
            // Go to THEN, so the block of the IF is checked too.
            nesting = startNesting;
            while (!atBlockEnd() && !atStatementStart() && !see("THEN")) next();
            match("THEN");
        }
    }

    // ---------- Values ----------

    // expression -> term ( ( + | - ) term )*
    // readTerm() does * and / first, so 2 + 3 * 4 gives 14.
    Expr readExpression() {
        Expr left = readTerm();
        while (see("PLUS") || see("MINUS")) {
            Token op = nextOperator();
            left = {op, {left, readTerm()}};
        }
        return left;
    }

    // term -> factor ( ( * | / ) factor )*
    Expr readTerm() {
        Expr left = readFactor();
        while (see("STAR") || see("SLASH")) {
            Token op = nextOperator();
            left = {op, {left, readFactor()}};
        }
        return left;
    }

    // factor -> number | text | name | - factor | ( expression )
    Expr readFactor() {
        nesting++;
        if (nesting > MAX_NESTING) fail("S008", "expression is nested too deeply");
        Expr value;
        if (see("INTEGER") || see("STRING") || see("IDENTIFIER")) {
            value.token = next();
        } else if (see("MINUS")) {
            value.token = next();
            value.parts.push_back(readFactor());
        } else if (match("LEFT_PAREN")) {
            value = readExpression();
            need("RIGHT_PAREN", "expected ')' to close '('");
        } else {
            fail("S001", "expected a value, but found " + found());
        }
        nesting--;
        return value;
    }

    Token nextOperator() {
        operators++;
        if (operators > MAX_OPERATORS) {
            fail("S008", "expression is too long; split it into several statements");
        }
        return next();
    }

    // ---------- Looking at tokens ----------

    const Token& current() { return tokens[index]; }
    bool see(const string& type) { return current().type == type; }
    const Token& next() { return tokens[index++]; }  // gives this token, goes to the next

    // Like see(), but also goes to the next token.
    bool match(const string& type) {
        if (!see(type)) return false;
        next();
        return true;
    }

    // The next token must have this type.
    Token need(const string& type, const string& message) {
        if (!see(type)) fail("S001", message + ", but found " + found());
        return next();
    }

    void needSemicolon() {
        if (match("SEMICOLON")) return;

        // The ';' belongs just after the token before, so show the error there.
        Token before = tokens[index - 1];
        Token place = before;
        place.column += before.length;
        place.length = 1;
        report(place, "S002", "missing ';' after '" + before.lexeme + "'");

        // Go on when a new instruction starts here. Only the ';' was forgotten.
        bool nextStarts = atStatementStart() || atBlockEnd() || current().line > before.line;
        if (!nextStarts) throw SyntaxError();
    }

    bool atBlockEnd() { return see("STOP") || see("ENDIF") || see("ELSE") || see("END_OF_FILE"); }

    bool atStatementStart() {
        return see("INT") || see("MOVE") || see("TURN") || see("WAIT") || see("PRINT") || see("IF");
    }

    // The current token as text for a message.
    string found() { return see("END_OF_FILE") ? "end of file" : "'" + current().lexeme + "'"; }

    // ---------- Errors ----------

    // Saves an error and goes on.
    void report(const Token& at, const string& code, const string& message) {
        addProblem(problems, "Syntax", code, at, message);
    }

    // Saves an error at the current token and leaves this instruction.
    [[noreturn]] void fail(const string& code, const string& message) {
        report(current(), code, message);
        throw SyntaxError();
    }

    // move 5;    "did you mean MOVE?"
    void unknownInstruction(const Token& name) {
        string help = "an assignment needs '=' after the variable name";
        string word = toCapitals(name.lexeme);
        if (isKeyword(word)) {
            help = "did you mean '" + word + "'? Keywords are written in capital letters";
        }
        report(name, "S006", "unknown instruction '" + name.lexeme + "'; " + help);
        throw SyntaxError();
    }

    // Skips the rest of a wrong instruction, so later errors are found too.
    void skipStatement() {
        while (!atBlockEnd() && !atStatementStart()) {
            if (match("SEMICOLON")) return;
            next();
        }
    }
};

vector<Stmt> runParser(const vector<Token>& tokens, vector<Diagnostic>& problems) {
    return Parser(tokens, problems).run();
}