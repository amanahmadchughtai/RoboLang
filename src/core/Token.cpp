#include "Token.h"

#include <cctype>

namespace robolang {

// The name of every token, in the same order as the list in Token.h.
static const char* names[] = {
    "START", "STOP", "MOVE", "FORWARD", "BACKWARD", "TURN", "LEFT", "RIGHT", "WAIT", "INT", "PRINT",
    "IF", "THEN", "ELSE", "ENDIF",
    "IDENTIFIER", "INTEGER", "STRING",
    "PLUS", "MINUS", "STAR", "SLASH", "ASSIGN",
    "EQUAL", "NOT_EQUAL", "LESS", "LESS_EQUAL", "GREATER", "GREATER_EQUAL",
    "LEFT_PAREN", "RIGHT_PAREN", "SEMICOLON",
    "END_OF_FILE"
};

const char* tokenName(TokenType type) {
    return names[static_cast<int>(type)];
}

const char* tokenCategory(TokenType type) {
    if (isKeyword(type)) return "Keyword";
    if (type == TokenType::Identifier) return "Identifier";
    if (type <= TokenType::String) return "Literal";
    if (type <= TokenType::GreaterEqual) return "Operator";
    if (type <= TokenType::Semicolon) return "Punctuation";
    return "End";
}

// Keywords come first in the list. ENDIF is the last keyword.
bool isKeyword(TokenType type) {
    return type <= TokenType::EndIf;
}

bool isComparison(TokenType type) {
    return type >= TokenType::Equal && type <= TokenType::GreaterEqual;
}

// Compares the word with every keyword.
bool lookupKeyword(const std::string& word, TokenType& type) {
    int lastKeyword = static_cast<int>(TokenType::EndIf);
    for (int i = 0; i <= lastKeyword; i++) {
        if (word == names[i]) {
            type = static_cast<TokenType>(i);
            return true;
        }
    }
    return false;
}

std::string keywordSuggestion(const std::string& word) {
    std::string capitals;
    for (unsigned char letter : word) capitals += static_cast<char>(std::toupper(letter));

    TokenType type;
    if (lookupKeyword(capitals, type)) return capitals;
    return "";
}

} // namespace robolang
