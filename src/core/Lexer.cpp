// STEP 1 - Lexer: reads the program letter by letter and makes tokens.
#include "Compiler.h"
#include <climits>
#include <map>

static bool isDigit(char c) { return c >= '0' && c <= '9'; }
static bool isLetter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

class Lexer {
public:
    Lexer(const string& text, vector<Diagnostic>& list) : source(text), problems(list) {}

    vector<Token> run() {
        if (source.compare(0, 3, "\xEF\xBB\xBF") == 0) position = 3;  // hidden bytes of Notepad
        skipSpaces();
        while (!atEnd()) {
            startToken();
            if (isLetter(peek())) readWord();
            else if (isDigit(peek())) readNumber();
            else if (peek() == '"') readString();
            else readSymbol();
            skipSpaces();
        }
        startToken();
        addToken("END_OF_FILE");
        return tokens;
    }

private:
    const string& source;          // the program text
    vector<Diagnostic>& problems;  // errors go here
    vector<Token> tokens;          // tokens go here
    Token token;                   // the token we are reading now
    size_t start = 0;              // where this token starts
    size_t position = 0;           // the letter we are at
    int line = 1;
    int column = 1;

    // ---------- One function for each kind of token ----------

    // MOVE is a keyword, steps is a name.
    void readWord() {
        while (isLetter(peek()) || isDigit(peek())) next();
        addToken(isKeyword(currentText()) ? currentText() : "IDENTIFIER");
    }

    // 25
    void readNumber() {
        long long value = 0;
        bool wrong = false;  // true for 12abc and 3.5
        while (isDigit(peek()) || isLetter(peek()) || (peek() == '.' && isDigit(peek(1)))) {
            if (!isDigit(peek())) wrong = true;
            else if (value <= INT_MAX) value = value * 10 + (peek() - '0');  // 2, then 25
            next();
        }
        if (wrong) {
            error("L003", "malformed number '" + currentText() + "'; only whole numbers are allowed");
        } else if (value > INT_MAX) {
            error("L004", "integer '" + currentText() + "' is too large; the maximum is 2147483647");
        } else {
            token.value = static_cast<int>(value);
        }
        addToken("INTEGER");
    }

    // "hello"
    void readString() {
        next();  // the opening quote
        while (!atEnd() && peek() != '"' && peek() != '\n' && peek() != '\r') {
            if (peek() == '\\') readEscape();
            else token.text += next();
        }
        if (peek() == '"') next();  // the closing quote
        else error("L002", "unterminated string; add a closing '\"' before the end of the line");
        addToken("STRING");
    }

    // \n means new line, \t means tab, \" and \\ mean " and \ .
    void readEscape() {
        char c = peek(1);
        if (c == 'n') token.text += '\n';
        else if (c == 't') token.text += '\t';
        else if (c == '"' || c == '\\') token.text += c;
        else {
            problems.push_back({"Lexical", "L005", "invalid escape sequence; use \\n, \\t, \\\" or \\\\",
                                line, column, 1});
            token.text += next();
            return;
        }
        next();
        next();
    }

    // + or ==
    void readSymbol() {
        static const map<string, string> symbols = {
            {"+", "PLUS"},        {"-", "MINUS"},          {"*", "STAR"},       {"/", "SLASH"},
            {"(", "LEFT_PAREN"},  {")", "RIGHT_PAREN"},    {";", "SEMICOLON"},  {"=", "ASSIGN"},
            {"<", "LESS"},        {">", "GREATER"},        {"==", "EQUAL"},     {"!=", "NOT_EQUAL"},
            {"<=", "LESS_EQUAL"}, {">=", "GREATER_EQUAL"}};

        // Try two letters first, so "==" is not read as "=" and "=".
        for (int size = 2; size >= 1; size--) {
            string part = source.substr(position, size);  // only one letter at the end of the file
            auto found = symbols.find(part);
            if (found == symbols.end()) continue;
            for (size_t i = 0; i < part.size(); i++) next();
            addToken(found->second);
            return;
        }

        unsigned char code = peek();
        next();
        if (code < 32 || code == 127) {  // cannot be shown on the screen
            error("L001", "invalid control character (code " + to_string(code) + ")");
        } else {
            error("L001", "invalid character '" + currentText() + "'");
        }
    }

    // ---------- Small helpers ----------

    bool atEnd() { return position >= source.size(); }

    // Looks at a letter but does not move. peek(1) looks at the one after it.
    char peek(size_t offset = 0) {
        return position + offset < source.size() ? source[position + offset] : '\0';
    }

    // Gives this letter and goes to the next one.
    string next() {
        size_t from = position;
        column++;
        if (source[position] == '\n') {
            line++;
            column = 1;
        }
        position++;
        // Letters of other languages have extra bytes. Take them too.
        while (!atEnd() && (source[position] & 0xC0) == 0x80) position++;
        return source.substr(from, position - from);
    }

    // Skips spaces, new lines and // comments.
    void skipSpaces() {
        while (!atEnd()) {
            char c = peek();
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                next();
            } else if (c == '/' && peek(1) == '/') {
                while (!atEnd() && peek() != '\n') next();
            } else {
                return;
            }
        }
    }

    void startToken() {
        token = Token();
        token.line = line;
        token.column = column;
        start = position;
    }

    string currentText() { return source.substr(start, position - start); }

    void addToken(const string& type) {
        token.type = type;
        token.lexeme = currentText();
        token.length = column - token.column;
        tokens.push_back(token);
    }

    void error(const string& code, const string& message) {
        token.length = column - token.column;
        addProblem(problems, "Lexical", code, token, message);
    }
};

vector<Token> runLexer(const string& source, vector<Diagnostic>& problems) {
    return Lexer(source, problems).run();
}