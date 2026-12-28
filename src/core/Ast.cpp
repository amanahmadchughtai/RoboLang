#include "Ast.h"

namespace robolang {

// Puts quotes around a text and shows a new line as \n and a tab as \t.
static std::string quoted(const std::string& text) {
    std::string result = "\"";
    for (char c : text) {
        if (c == '\n') result += "\\n";
        else if (c == '\t') result += "\\t";
        else if (c == '"') result += "\\\"";
        else if (c == '\\') result += "\\\\";
        else result += c;
    }
    result += "\"";
    return result;
}

static TreeNode makeNode(const std::string& label, int line, int column) {
    TreeNode node;
    node.label = label;
    node.line = line;
    node.column = column;
    return node;
}

// Makes the tree of one expression. It calls itself for the smaller parts.
static TreeNode exprNode(const Expr& expr) {
    TreeNode node = makeNode("", expr.line, expr.column);
    switch (expr.kind) {
        case ExprKind::Integer:
            node.label = "Integer " + std::to_string(expr.number);
            break;
        case ExprKind::String:
            node.label = "String " + quoted(expr.text);
            break;
        case ExprKind::Variable:
            node.label = "Variable " + expr.text;
            break;
        case ExprKind::Unary:
            node.label = "Negate -";
            node.children.push_back(exprNode(*expr.left));
            break;
        case ExprKind::Binary:
            node.label = std::string("Binary ") + expr.op;
            node.children.push_back(exprNode(*expr.left));
            node.children.push_back(exprNode(*expr.right));
            break;
    }
    return node;
}

static TreeNode stmtNode(const Stmt& stmt);  // written below blockNode

static TreeNode blockNode(const std::string& label, const Block& block, int line, int column) {
    TreeNode node = makeNode(label, line, column);
    for (const StmtPtr& stmt : block) node.children.push_back(stmtNode(*stmt));
    return node;
}

static TreeNode ifNode(const Stmt& stmt) {
    const Condition& test = stmt.condition;
    TreeNode condition = makeNode("Condition " + test.op, test.line, test.column);
    condition.children.push_back(exprNode(*test.left));
    condition.children.push_back(exprNode(*test.right));

    TreeNode node = makeNode("If", stmt.line, stmt.column);
    node.children.push_back(condition);
    node.children.push_back(blockNode("Then", stmt.thenBlock, stmt.line, stmt.column));
    if (stmt.hasElse) {
        node.children.push_back(blockNode("Else", stmt.elseBlock, stmt.line, stmt.column));
    }
    return node;
}

// Makes the tree of one instruction.
static TreeNode stmtNode(const Stmt& stmt) {
    if (stmt.kind == StmtKind::If) return ifNode(stmt);

    TreeNode node = makeNode("", stmt.line, stmt.column);
    if (stmt.kind == StmtKind::Declare) node.label = "Declare INT " + stmt.name;
    if (stmt.kind == StmtKind::Assign) node.label = "Assign " + stmt.name;
    if (stmt.kind == StmtKind::Move) node.label = stmt.forward ? "Move FORWARD" : "Move BACKWARD";
    if (stmt.kind == StmtKind::Turn) node.label = stmt.left ? "Turn LEFT" : "Turn RIGHT";
    if (stmt.kind == StmtKind::Wait) node.label = "Wait";
    if (stmt.kind == StmtKind::Print) node.label = "Print";

    // TURN has no value. All other instructions have one.
    if (stmt.value) node.children.push_back(exprNode(*stmt.value));
    return node;
}

TreeNode buildTree(const Program& program) {
    return blockNode("Program", program.statements, 1, 1);
}

// Writes the children of a node. `indent` is the space on the left side.
static void writeChildren(const TreeNode& node, const std::string& indent, std::string& result) {
    for (std::size_t i = 0; i < node.children.size(); i++) {
        const TreeNode& child = node.children[i];
        bool isLast = (i + 1 == node.children.size());
        if (isLast) {
            result += indent + "`-- " + child.label + "\n";
            writeChildren(child, indent + "    ", result);
        } else {
            result += indent + "|-- " + child.label + "\n";
            writeChildren(child, indent + "|   ", result);
        }
    }
}

std::string treeToText(const TreeNode& root) {
    std::string result = root.label + "\n";
    writeChildren(root, "", result);
    return result;
}

} // namespace robolang
