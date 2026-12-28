// The syntax tree (AST: Abstract Syntax Tree).
// The parser builds it. The semantic analyzer and the simulator read it.
#pragma once
#include <memory>
#include <string>
#include <vector>

namespace robolang {

// ---------- Expression: something that has a value ----------

enum class ExprKind {
    Integer,   // 5
    String,    // "hello"
    Variable,  // steps
    Unary,     // -x        (x is in `left`)
    Binary     // a + b     (a is in `left`, b is in `right`)
};

// unique_ptr is a pointer that deletes its object by itself.
struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

// One struct for all kinds. Each kind uses only the fields it needs.
struct Expr {
    ExprKind kind = ExprKind::Integer;
    int line = 0;
    int column = 0;
    int length = 1;

    int number = 0;    // Integer: the value
    std::string text;  // String: the text.  Variable: the name
    char op = ' ';     // Binary: + - * /
    ExprPtr left;      // Unary and Binary
    ExprPtr right;     // Binary
};

// The test of an IF, for example: steps > 3
struct Condition {
    ExprPtr left;
    std::string op;  // == != < <= > >=
    ExprPtr right;
    int line = 0;
    int column = 0;
};

// ---------- Statement: one instruction ----------

enum class StmtKind {
    Declare,  // INT x = 5;
    Assign,   // x = 5;
    Move,     // MOVE FORWARD 5;
    Turn,     // TURN LEFT;
    Wait,     // WAIT 2;
    Print,    // PRINT "hello";
    If        // IF x > 3 THEN ... ELSE ... ENDIF
};

struct Stmt;
using StmtPtr = std::unique_ptr<Stmt>;
using Block = std::vector<StmtPtr>;  // a list of instructions

// One struct for all kinds. Each kind uses only the fields it needs.
struct Stmt {
    StmtKind kind = StmtKind::Declare;
    int line = 0;
    int column = 0;

    std::string name;     // Declare and Assign: the variable name
    int nameLine = 0;     // Declare: where the name is written
    int nameColumn = 0;
    ExprPtr value;        // the new value, distance, time or printed value
    bool forward = true;  // Move: false means BACKWARD
    bool left = true;     // Turn: false means RIGHT

    Condition condition;  // If
    Block thenBlock;      // If: runs when the condition is true
    Block elseBlock;      // If: runs when the condition is false
    bool hasElse = false;
};

// The whole program is a list of instructions.
struct Program {
    Block statements;
};

// ---------- Showing the tree on the screen ----------

struct TreeNode {
    std::string label;
    int line = 0;
    int column = 0;
    std::vector<TreeNode> children;
};

TreeNode buildTree(const Program& program);
std::string treeToText(const TreeNode& root);

} // namespace robolang
