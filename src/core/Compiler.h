// Things that every backend file uses.
#pragma once
#include <string>
#include <vector>
using namespace std;

// One small piece of the program: a word, a number or a symbol.
struct Token {
    string type;    // "MOVE", "INTEGER", "SEMICOLON" ...
    string lexeme;  // the exact text from the program
    string text;    // for a string: the text without quotes
    int value = 0;  // for a number: its value
    int line = 1;
    int column = 1;
    int length = 0;
};

// Something that has a value: 5, steps, -x or a + b.
struct Expr {
    Token token;         // the number, the name or the operator
    vector<Expr> parts;  // empty for 5, one part for -x, two parts for a + b
};

// One instruction.
struct Stmt {
    Token token;        // the first word: MOVE, TURN, IF, INT ... or a name
    Token name;         // INT x = 5; and x = 5;    the variable
    string direction;   // FORWARD, BACKWARD, LEFT or RIGHT
    Expr value;         // distance, time, printed value or the IF condition
    vector<Stmt> thenBlock;
    vector<Stmt> elseBlock;
    bool hasElse = false;
};

// What we know about a value before the program runs.
struct Value {
    string type;  // "INT", "STRING" or "ERROR"
    bool known = false;
    int number = 0;
};

// One variable of the program.
struct Symbol {
    string name;
    int scope = 0;  // 0 = whole program, 1 or more = inside an IF
    int line = 0;
    int column = 0;
    Value value;
    bool used = false;
    bool open = true;  // false after the ENDIF of its block
};

// One message for the user. Codes that start with W are warnings.
struct Diagnostic {
    string phase;  // "Lexical", "Syntax", "Semantic" or "Runtime"
    string code;   // for example "M001"
    string message;
    int line;
    int column;
    int length;
};

// Everything the compiler found out.
struct CompileResult {
    vector<Token> tokens;
    vector<Stmt> program;
    vector<Symbol> symbols;
    vector<Diagnostic> diagnostics;
    string lexical = "NOT RUN";  // or "PASSED" or "FAILED"
    string syntax = "NOT RUN";
    string semantic = "NOT RUN";
    bool valid() const { return semantic == "PASSED"; }
};

// One thing the robot did.
struct Step {
    string kind;      // MOVE, TURN, WAIT or PRINT
    int line;
    long long x;      // where the robot is now
    long long y;
    int heading;      // 0 = North, 1 = East, 2 = South, 3 = West
    int amount;       // cells moved or seconds waited
    string text;
};

struct Simulation {
    vector<Step> steps;
    vector<Diagnostic> diagnostics;  // at most one runtime error
    long long distance = 0;
    long long waited = 0;
    bool completed = false;  // true when the robot reached STOP
};

// The syntax tree in a form that is easy to show on the screen.
struct TreeNode {
    string label;
    int line;
    int column;
    vector<TreeNode> children;
};

// The three steps, and one function that calls all of them.
vector<Token> runLexer(const string& source, vector<Diagnostic>& problems);
vector<Stmt> runParser(const vector<Token>& tokens, vector<Diagnostic>& problems);
vector<Symbol> runSemantic(const vector<Stmt>& program, vector<Diagnostic>& problems);
CompileResult compile(const string& source);

// Runs a correct program.
Simulation simulate(const CompileResult& compiled);
string headingName(int heading);

// Shows the syntax tree.
TreeNode buildTree(const vector<Stmt>& program);
string treeToText(const TreeNode& root);

// Small helpers (Compiler.cpp).
bool isKeyword(const string& word);
string toCapitals(string word);
string tokenCategory(const string& type);
void addProblem(vector<Diagnostic>& problems, const string& phase, const string& code,
                const Token& at, const string& message);
bool isWarning(const Diagnostic& d);
int countErrors(const vector<Diagnostic>& problems);
string format(const Diagnostic& d);
string calculate(const string& op, int a, int b, int& answer);
bool compare(const string& op, int a, int b);
