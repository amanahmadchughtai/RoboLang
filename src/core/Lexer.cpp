#include "Lexer.h"

#include <climits>
#include <map>

namespace robolang {

// All symbols of RoboLang and their token types.
static const std::map<std::string, TokenType> symbolTypes = {
    {"+", TokenType::Plus},       {"-", TokenType::Minus},
    {"*", TokenType::Star},       {"/", TokenType::Slash},
    {"(", TokenType::LeftParen},  {")", TokenType::RightParen},
    {";", TokenType::Semicolon},  {"=", TokenType::Assign},
    {"<", TokenType::Less},       {">", TokenType::Greater},
    {"<=", TokenType::LessEqual}, {">=", TokenType::GreaterEqual},
    {"==", TokenType::Equal},     {"!=", TokenType::NotEqual},
};

static bool isDigit(char c) { return c >= '0' && c <= '9'; }
static bool isLetter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

Lexer::Lexer(const std::string& source, DiagnosticBag& diagnostics)
    : source_(source), diagnostics_(diagnostics) {
    // Notepad can put three hidden bytes at the start of a file. Skip them.
    if (source_.compare(0, 3, "\xEF\xBB\xBF") == 0) position_ = 3;
}

// ---------- Main loop ----------

std::vector<Token> Lexer::tokenize() {
    skipWhitespaceAndComments();
    while (!atEnd()) {
        markStart();
        scanToken();
        skipWhitespaceAndComments();
    }
    markStart();
    add(TokenType::EndOfFile);
    return tokens_;
}

// The first letter tells us what comes next.
void Lexer::scanToken() {
    if (isLetter(peek())) scanWord();
    else if (isDigit(peek())) scanNumber();
    else if (peek() == '"') scanString();
    else scanSymbol();
}

// ---------- One function for each kind of token ----------

// MOVE is a keyword, steps is a name.
void Lexer::scanWord() {
    while (isLetter(peek()) || isDigit(peek())) advance();

    TokenType type = TokenType::Identifier;
    lookupKeyword(currentText(), type);  // changes the type if it is a keyword
    add(type);
}

// 25
void Lexer::scanNumber() {
    long long value = 0;
    bool wrong = false;  // true for 12abc and 3.5

    while (isDigit(peek()) || isLetter(peek()) || (peek() == '.' && isDigit(peek(1)))) {
        if (!isDigit(peek())) wrong = true;
        else if (value <= INT_MAX) value = value * 10 + (peek() - '0');  // 2, then 25
        advance();
    }

    if (wrong) {
        error("L003", "malformed number '" + currentText() + "'; only whole numbers are allowed");
        value = 1;
    } else if (value > INT_MAX) {
        error("L004", "integer '" + currentText() + "' is too large; the maximum is " +
                          std::to_string(INT_MAX));
        value = INT_MAX;
    }
    add(TokenType::Integer, static_cast<int>(value));
}

// "hello"
void Lexer::scanString() {
    std::string text;
    advance();  // the opening quote

    while (!atEnd() && peek() != '"' && peek() != '\n' && peek() != '\r') {
        if (peek() == '\\') {
            char next = peek(1);
            if (next == 'n' || next == 't' || next == '"' || next == '\\') {
                if (next == 'n') next = '\n';  // \n means new line
                if (next == 't') next = '\t';  // \t means tab
                text += next;
                advance();
                advance();
                continue;
            }
            diagnostics_.error(Phase::Lexical, "L005", line_, column_, 1,
                               "invalid escape sequence; use \\n, \\t, \\\" or \\\\");
        }
        std::size_t from = position_;
        advance();
        text += source_.substr(from, position_ - from);
    }

    if (peek() == '"') advance();  // the closing quote
    else error("L002", "unterminated string; add a closing '\"' before the end of the line");
    add(TokenType::String, 0, text);
}

// + or ==
void Lexer::scanSymbol() {
    // Try two letters first, so "==" is not read as "=" and "=".
    for (int length = 2; length >= 1; length--) {
        auto found = symbolTypes.find(source_.substr(position_, length));
        if (found != symbolTypes.end()) {
            for (int i = 0; i < length; i++) advance();
            add(found->second);
            return;
        }
    }

    // Not in the table, so it is an error.
    int code = static_cast<unsigned char>(peek());
    advance();
    if (code < 32 || code == 127) {  // cannot be shown on the screen
        error("L001", "invalid control character (code " + std::to_string(code) + ")");
    } else {
        error("L001", "invalid character '" + currentText() + "'");
    }
}

// ---------- Small helpers ----------

bool Lexer::atEnd() const { return position_ >= source_.size(); }

// Looks at a letter. peek(1) looks at the one after it.
char Lexer::peek(std::size_t offset) const {
    if (position_ + offset >= source_.size()) return '\0';
    return source_[position_ + offset];
}

// Goes to the next letter and counts lines and columns.
void Lexer::advance() {
    if (atEnd()) return;
    if (source_[position_] == '\n') {
        line_++;
        column_ = 1;
    } else {
        column_++;
    }
    position_++;
    // Letters of other languages have extra bytes. Skip them.
    while (!atEnd() && (source_[position_] & 0xC0) == 0x80) position_++;
}

void Lexer::skipWhitespaceAndComments() {
    while (!atEnd()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
        } else if (c == '/' && peek(1) == '/') {
            while (!atEnd() && peek() != '\n') advance();
        } else {
            return;
        }
    }
}

// Remembers where a token starts.
void Lexer::markStart() {
    startPosition_ = position_;
    startLine_ = line_;
    startColumn_ = column_;
}

std::string Lexer::currentText() const {
    return source_.substr(startPosition_, position_ - startPosition_);
}

void Lexer::add(TokenType type, int value, const std::string& text) {
    int length = column_ - startColumn_;
    tokens_.push_back({type, currentText(), text, value, startLine_, startColumn_, length});
}

void Lexer::error(const std::string& code, const std::string& message) {
    int length = column_ - startColumn_;
    diagnostics_.error(Phase::Lexical, code, startLine_, startColumn_, length, message);
}

} // namespace robolang
