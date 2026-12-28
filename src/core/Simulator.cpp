#include "Simulator.h"

#include "Arithmetic.h"

#include <map>

namespace robolang {

const char* toString(Heading heading) {
    static const char* names[] = {"North", "East", "South", "West"};
    return names[static_cast<int>(heading)];
}

// Turns to the right a number of times: North -> East -> South -> West -> North
static Heading turnRight(Heading heading, int times) {
    return static_cast<Heading>((static_cast<int>(heading) + times) % 4);
}

// Goes through the syntax tree and does what every instruction says.
class Executor {
public:
    Simulation simulation;  // the result

    void run(const Program& program) {
        try {
            runBlock(program.statements);
            simulation.completed = true;
        } catch (const RuntimeError&) {
            // fail() has already saved the message.
        }
    }

private:
    struct RuntimeError {};  // thrown to stop the program

    std::map<std::string, int> variables_;  // name -> value
    long long x_ = 0;
    long long y_ = 0;
    Heading heading_ = Heading::North;

    // ---------- Instructions ----------

    void runBlock(const Block& block) {
        for (const StmtPtr& stmt : block) runStatement(*stmt);
    }

    void runStatement(const Stmt& stmt) {
        switch (stmt.kind) {
            case StmtKind::Declare: variables_[stmt.name] = evaluate(*stmt.value); break;
            case StmtKind::Assign:  variables_[stmt.name] = evaluate(*stmt.value); break;
            case StmtKind::Move:    runMove(stmt); break;
            case StmtKind::Turn:    runTurn(stmt); break;
            case StmtKind::Wait:    runWait(stmt); break;
            case StmtKind::Print:   runPrint(stmt); break;
            case StmtKind::If:      runIf(stmt); break;
        }
    }

    void runMove(const Stmt& stmt) {
        int cells = evaluatePositive(*stmt.value, "MOVE distance");
        long long change = cells;
        if (!stmt.forward) change = -change;

        if (heading_ == Heading::North) y_ += change;
        if (heading_ == Heading::South) y_ -= change;
        if (heading_ == Heading::East) x_ += change;
        if (heading_ == Heading::West) x_ -= change;

        simulation.distance += cells;
        std::string text = stmt.forward ? "Move forward " : "Move backward ";
        addStep(StepKind::Move, stmt, cells, text + std::to_string(cells));
    }

    void runTurn(const Stmt& stmt) {
        // Three turns to the right are the same as one turn to the left.
        heading_ = turnRight(heading_, stmt.left ? 3 : 1);
        std::string text = stmt.left ? "Turn left" : "Turn right";
        addStep(StepKind::Turn, stmt, 0, text + ", now facing " + toString(heading_));
    }

    void runWait(const Stmt& stmt) {
        int seconds = evaluatePositive(*stmt.value, "WAIT time");
        simulation.waited += seconds;
        addStep(StepKind::Wait, stmt, seconds, "Wait " + std::to_string(seconds) + " s");
    }

    void runPrint(const Stmt& stmt) {
        bool isText = (stmt.value->kind == ExprKind::String);
        addStep(StepKind::Print, stmt, 0,
                isText ? stmt.value->text : std::to_string(evaluate(*stmt.value)));
    }

    void runIf(const Stmt& stmt) {
        int left = evaluate(*stmt.condition.left);
        int right = evaluate(*stmt.condition.right);
        if (compare(stmt.condition.op, left, right)) runBlock(stmt.thenBlock);
        else runBlock(stmt.elseBlock);
    }

    // Writes down what the robot did and where it is now.
    void addStep(StepKind kind, const Stmt& stmt, int amount, const std::string& text) {
        simulation.steps.push_back({kind, stmt.line, x_, y_, heading_, amount, text});
    }

    // ---------- Values ----------

    int evaluate(const Expr& expr) {
        switch (expr.kind) {
            case ExprKind::Integer:  return expr.number;
            case ExprKind::Variable: return variables_[expr.text];
            case ExprKind::Unary:    return calculateOrFail(expr, '-', 0, evaluate(*expr.left));
            case ExprKind::Binary: {
                int left = evaluate(*expr.left);
                int right = evaluate(*expr.right);
                return calculateOrFail(expr, expr.op, left, right);
            }
            case ExprKind::String: break;  // phase 3 does not allow this
        }
        return 0;
    }

    int calculateOrFail(const Expr& at, char op, int left, int right) {
        int answer = 0;
        ArithmeticStatus status = calculate(op, left, right, answer);
        if (status == ArithmeticStatus::DivisionByZero) fail(at, "R002", "division by zero");
        if (status == ArithmeticStatus::Overflow) {
            fail(at, "R003", "the result is outside the INT range");
        }
        return answer;
    }

    // MOVE and WAIT need a number greater than 0.
    int evaluatePositive(const Expr& expr, const std::string& what) {
        int value = evaluate(expr);
        if (value <= 0) {
            fail(expr, "R001",
                 what + " must be greater than 0, but it is " + std::to_string(value));
        }
        return value;
    }

    // Saves the error and stops the program.
    void fail(const Expr& at, const std::string& code, const std::string& message) {
        simulation.diagnostics.error(Phase::Runtime, code, at.line, at.column, at.length, message);
        throw RuntimeError{};
    }
};

Simulation simulate(const CompileResult& compiled) {
    Executor executor;
    if (compiled.valid()) executor.run(compiled.program);
    return executor.simulation;
}

} // namespace robolang
