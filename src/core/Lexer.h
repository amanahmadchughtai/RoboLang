// PHASE 1 - Lexical analysis.
// The lexer reads the program letter by letter and makes a list of tokens.
#pragma once
#include "Diagnostics.h"
#include "Token.h"

#include <string>
#include <vector>

namespace robolang {

class Lexer {
public:
    Lexer(const std::string& source, DiagnosticBag& diagnostics);

    // Reads the whole program. The last token is always EndOfFile.
    // The lexer does not stop at an error, so it can report all of them.
    std::vector<Token> tokenize();

private:
    // Reading letters
    bool atEnd() const;
    char peek(std::size_t offset = 0) const;  // looks at a letter, does not move
    void advance();                           // moves to the next letter
    void skipWhitespaceAndComments();

    // Reading one token
    void scanToken();
    void scanWord();
    void scanNumber();
    void scanString();
    void scanSymbol();

    // Saving the result
    void markStart();                 // remembers where the token starts
    std::string currentText() const;  // the text from the start until here
    void add(TokenType type, int value = 0, const std::string& text = "");
    void error(const std::string& code, const std::string& message);

    const std::string& source_;   // the program text
    DiagnosticBag& diagnostics_;  // errors go here
    std::vector<Token> tokens_;   // tokens go here

    // Where we are now
    std::size_t position_ = 0;
    int line_ = 1;
    int column_ = 1;

    // Where the current token started
    std::size_t startPosition_ = 0;
    int startLine_ = 1;
    int startColumn_ = 1;
};

} // namespace robolang
