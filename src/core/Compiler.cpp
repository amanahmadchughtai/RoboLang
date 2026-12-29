// Runs the three steps one after another. The small helpers are here too.
#include "Compiler.h"
#include <algorithm>
#include <climits>

CompileResult compile(const string& source) {
    CompileResult result;

    // Step 1: text -> tokens
    result.tokens = runLexer(source, result.diagnostics);
    result.lexical = countErrors(result.diagnostics) == 0 ? "PASSED" : "FAILED";
    if (result.lexical == "FAILED") return result;

    // Step 2: tokens -> syntax tree
    result.program = runParser(result.tokens, result.diagnostics);
    result.syntax = countErrors(result.diagnostics) == 0 ? "PASSED" : "FAILED";
    if (result.syntax == "FAILED") return result;

    // Step 3: check the meaning
    result.symbols = runSemantic(result.program, result.diagnostics);
    result.semantic = countErrors(result.diagnostics) == 0 ? "PASSED" : "FAILED";
    return result;
}

// ---------- Words ----------

bool isKeyword(const string& word) {
    static const vector<string> keywords = {
        "START", "STOP", "MOVE", "FORWARD", "BACKWARD", "TURN", "LEFT", "RIGHT",
        "WAIT", "INT", "PRINT", "IF", "THEN", "ELSE", "ENDIF"};
    return find(keywords.begin(), keywords.end(), word) != keywords.end();
}

string toCapitals(string word) {
    for (char& c : word) {
        if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    }
    return word;
}

string tokenCategory(const string& type) {
    if (isKeyword(type)) return "Keyword";
    if (type == "IDENTIFIER") return "Identifier";
    if (type == "INTEGER" || type == "STRING") return "Literal";
    if (type == "END_OF_FILE") return "End";
    if (type == "LEFT_PAREN" || type == "RIGHT_PAREN" || type == "SEMICOLON") return "Punctuation";
    return "Operator";
}

// ---------- Messages ----------

void addProblem(vector<Diagnostic>& problems, const string& phase, const string& code,
                const Token& at, const string& message) {
    problems.push_back({phase, code, message, at.line, at.column, max(1, at.length)});
}

bool isWarning(const Diagnostic& d) { return d.code[0] == 'W'; }

int countErrors(const vector<Diagnostic>& problems) {
    int count = 0;
    for (const Diagnostic& d : problems) {
        if (!isWarning(d)) count++;
    }
    return count;
}

// "Semantic Error [M001] line 3, column 5: ..."
string format(const Diagnostic& d) {
    return d.phase + (isWarning(d) ? " Warning [" : " Error [") + d.code + "] line " +
           to_string(d.line) + ", column " + to_string(d.column) + ": " + d.message;
}

// ---------- Maths ----------

// Works out "a op b". Returns "" when it worked, or the reason when it did not.
string calculate(const string& op, int a, int b, int& answer) {
    if (op == "/" && b == 0) return "division by zero";

    long long big = a;  // long long has more space than int
    if (op == "+") big += b;
    if (op == "-") big -= b;
    if (op == "*") big *= b;
    if (op == "/") big /= b;

    if (big > INT_MAX || big < INT_MIN) return "the result is outside the INT range";
    answer = static_cast<int>(big);
    return "";
}

// Works out a condition such as a < b.
bool compare(const string& op, int a, int b) {
    if (op == "==") return a == b;
    if (op == "!=") return a != b;
    if (op == "<") return a < b;
    if (op == "<=") return a <= b;
    if (op == ">") return a > b;
    return a >= b;
}