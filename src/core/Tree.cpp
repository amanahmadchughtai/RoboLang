// Makes the syntax tree ready to be shown on the screen.
#include "Compiler.h"

// Makes the node of one expression. It calls itself for the smaller parts.
static TreeNode exprNode(const Expr& expr) {
    const Token& token = expr.token;
    string label = "Variable " + token.lexeme;
    if (token.type == "INTEGER") label = "Integer " + to_string(token.value);
    if (token.type == "STRING") label = "String " + token.lexeme;
    if (expr.parts.size() == 1) label = "Negate -";
    if (expr.parts.size() == 2) label = "Binary " + token.lexeme;

    TreeNode node = {label, token.line, token.column, {}};
    for (const Expr& part : expr.parts) node.children.push_back(exprNode(part));
    return node;
}

static TreeNode blockNode(const string& label, const vector<Stmt>& block, int line, int column);

// Makes the node of one instruction.
static TreeNode stmtNode(const Stmt& stmt) {
    const Token& token = stmt.token;
    TreeNode node = {"", token.line, token.column, {}};
    if (token.type == "INT") node.label = "Declare INT " + stmt.name.lexeme;
    if (token.type == "IDENTIFIER") node.label = "Assign " + stmt.name.lexeme;
    if (token.type == "MOVE") node.label = "Move " + stmt.direction;
    if (token.type == "TURN") node.label = "Turn " + stmt.direction;
    if (token.type == "WAIT") node.label = "Wait";
    if (token.type == "PRINT") node.label = "Print";
    if (token.type == "IF") node.label = "If";

    if (token.type == "TURN") return node;  // TURN has no value
    TreeNode value = exprNode(stmt.value);
    if (token.type == "IF") value.label = "Condition " + stmt.value.token.lexeme;
    node.children.push_back(value);
    if (token.type == "IF") {
        node.children.push_back(blockNode("Then", stmt.thenBlock, token.line, token.column));
    }
    if (stmt.hasElse) {
        node.children.push_back(blockNode("Else", stmt.elseBlock, token.line, token.column));
    }
    return node;
}

static TreeNode blockNode(const string& label, const vector<Stmt>& block, int line, int column) {
    TreeNode node = {label, line, column, {}};
    for (const Stmt& stmt : block) node.children.push_back(stmtNode(stmt));
    return node;
}

TreeNode buildTree(const vector<Stmt>& program) { return blockNode("Program", program, 1, 1); }

// Writes the children of a node. `space` is the empty space on the left.
static string childrenText(const TreeNode& node, const string& space) {
    string result;
    for (size_t i = 0; i < node.children.size(); i++) {
        bool last = i + 1 == node.children.size();
        result += space + (last ? "`-- " : "|-- ") + node.children[i].label + "\n";
        result += childrenText(node.children[i], space + (last ? "    " : "|   "));
    }
    return result;
}

string treeToText(const TreeNode& root) { return root.label + "\n" + childrenText(root, ""); }