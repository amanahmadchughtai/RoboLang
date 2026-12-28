// A token is one small piece of the program: a word, a number or a symbol.
// Example: "MOVE FORWARD 5;" has four tokens: MOVE, FORWARD, 5 and ;
#pragma once
#include <string>

namespace robolang {

// All kinds of tokens. The order matters: the functions at the end of this
// file use it to find the group of a token.
enum class TokenType {
    // Keywords
    Start, Stop, Move, Forward, Backward, Turn, Left, Right, Wait, Int, Print,
    If, Then, Else, EndIf,
    // Names and values
    Identifier, Integer, String,
    // Operators
    Plus, Minus, Star, Slash, Assign,
    Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual,
    // Punctuation
    LeftParen, RightParen, Semicolon,
    // Marks the end of the program text
    EndOfFile
};

struct Token {
    TokenType type;
    std::string lexeme;  // the exact text from the program
    std::string text;    // for a string: the text without quotes
    int value;           // for a number: its value
    int line;            // where the token starts
    int column;
    int length;          // number of characters
};

const char* tokenName(TokenType type);      // for example "MOVE" or "SEMICOLON"
const char* tokenCategory(TokenType type);  // for example "Keyword" or "Operator"

bool isKeyword(TokenType type);     // START, MOVE, IF, ...
bool isComparison(TokenType type);  // == != < <= > >=

// If `word` is a keyword: stores its type in `type` and returns true.
bool lookupKeyword(const std::string& word, TokenType& type);

// Helps with wrong capital letters: "move" gives "MOVE".
// Gives an empty string when the word is not close to a keyword.
std::string keywordSuggestion(const std::string& word);

} // namespace robolang
