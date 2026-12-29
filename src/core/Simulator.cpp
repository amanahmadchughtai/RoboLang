// Runs a correct program and writes down every step of the robot.
// The robot starts at (0, 0) and looks north. Going north makes y bigger.
#include "Compiler.h"
#include <map>

string headingName(int heading) {
    static const string names[] = {"North", "East", "South", "West"};
    return names[heading];
}

class Robot {
public:
    Simulation result;

    void run(const vector<Stmt>& program) {
        try {
            runBlock(program);
            result.completed = true;
        } catch (RuntimeError) {
            // fail() has already saved the message.
        }
    }

private:
    struct RuntimeError {};      // thrown to stop the program
    map<string, int> variables;  // name -> value
    long long x = 0;
    long long y = 0;
    int heading = 0;  // 0 = North, 1 = East, 2 = South, 3 = West

    // ---------- Instructions ----------

    void runBlock(const vector<Stmt>& block) {
        for (const Stmt& stmt : block) runStatement(stmt);
    }

    void runStatement(const Stmt& stmt) {
        const string& type = stmt.token.type;
        if (type == "INT" || type == "IDENTIFIER") variables[stmt.name.lexeme] = valueOf(stmt.value);
        if (type == "MOVE") runMove(stmt);
        if (type == "TURN") runTurn(stmt);
        if (type == "WAIT") runWait(stmt);
        if (type == "PRINT") runPrint(stmt);
        if (type == "IF") runIf(stmt);
    }

    void runMove(const Stmt& stmt) {
        int cells = positiveValue(stmt.value, "MOVE distance");
        bool forward = stmt.direction == "FORWARD";
        long long change = forward ? cells : -static_cast<long long>(cells);
        if (heading == 0) y += change;
        if (heading == 1) x += change;
        if (heading == 2) y -= change;
        if (heading == 3) x -= change;
        result.distance += cells;
        addStep(stmt, cells, (forward ? "Move forward " : "Move backward ") + to_string(cells));
    }

    void runTurn(const Stmt& stmt) {
        bool left = stmt.direction == "LEFT";
        heading = (heading + (left ? 3 : 1)) % 4;  // 3 turns right = 1 turn left
        addStep(stmt, 0, (left ? "Turn left, now facing " : "Turn right, now facing ") +
                             headingName(heading));
    }

    void runWait(const Stmt& stmt) {
        int seconds = positiveValue(stmt.value, "WAIT time");
        result.waited += seconds;
        addStep(stmt, seconds, "Wait " + to_string(seconds) + " s");
    }

    void runPrint(const Stmt& stmt) {
        const Token& token = stmt.value.token;
        addStep(stmt, 0, token.type == "STRING" ? token.text : to_string(valueOf(stmt.value)));
    }

    void runIf(const Stmt& stmt) {
        int left = valueOf(stmt.value.parts[0]);
        int right = valueOf(stmt.value.parts[1]);
        bool yes = compare(stmt.value.token.lexeme, left, right);
        runBlock(yes ? stmt.thenBlock : stmt.elseBlock);
    }

    // Writes down what the robot did and where it is now.
    void addStep(const Stmt& stmt, int amount, const string& text) {
        result.steps.push_back({stmt.token.type, stmt.token.line, x, y, heading, amount, text});
    }

    // ---------- Values ----------

    int valueOf(const Expr& expr) {
        if (expr.token.type == "INTEGER") return expr.token.value;
        if (expr.token.type == "IDENTIFIER") return variables[expr.token.lexeme];

        int left = 0;  // -x is the same as 0 - x
        if (expr.parts.size() == 2) left = valueOf(expr.parts[0]);
        int right = valueOf(expr.parts.back());
        int answer = 0;
        string problem = calculate(expr.token.lexeme, left, right, answer);
        if (problem != "") fail(problem == "division by zero" ? "R002" : "R003", expr, problem);
        return answer;
    }

    // MOVE and WAIT need a number greater than 0.
    int positiveValue(const Expr& expr, const string& what) {
        int value = valueOf(expr);
        if (value <= 0) {
            fail("R001", expr, what + " must be greater than 0, but it is " + to_string(value));
        }
        return value;
    }

    // Saves the error and stops the program.
    void fail(const string& code, const Expr& at, const string& message) {
        addProblem(result.diagnostics, "Runtime", code, at.token, message);
        throw RuntimeError();
    }
};

Simulation simulate(const CompileResult& compiled) {
    Robot robot;
    if (compiled.valid()) robot.run(compiled.program);
    return robot.result;
}