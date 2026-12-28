// Stress check: compiles and simulates many random programs and verifies rules
// that must hold for every input. The same seed always gives the same programs.
// Run: robolang_random [programs] [seed]
#include "../src/core/Compiler.h"
#include "../src/core/Simulator.h"

#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>

using namespace robolang;

namespace {

std::mt19937 rng;

int pick(int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); }

std::string variable() { return std::string(1, static_cast<char>('a' + pick(4))); }

std::string expression(int depth) {
    switch (pick(depth > 0 ? 7 : 3)) {
        case 0: case 1: return std::to_string(pick(8));
        case 2: return pick(12) ? variable() : pick(2) ? "\"text\"" : "2147483647";
        case 3: return "-" + expression(depth - 1);
        case 4: return "(" + expression(depth - 1) + ")";
        default: return expression(depth - 1) + " " + "+-*/"[pick(4)] + " " + expression(depth - 1);
    }
}

std::string block(int depth);

std::string statement(int depth) {
    static const char* compareOps[] = {"==", "!=", "<", "<=", ">", ">="};
    switch (pick(depth > 0 ? 9 : 8)) {
        case 0: return "INT " + std::string(1, static_cast<char>('p' + pick(10))) + " = " + expression(2) + ";\n";
        case 1: case 2: return variable() + " = " + expression(2) + ";\n";
        case 3: case 4:
            return std::string("MOVE ") + (pick(2) ? "FORWARD " : "BACKWARD ") + expression(1) + ";\n";
        case 5: return pick(2) ? "TURN LEFT;\n" : "TURN RIGHT;\n";
        case 6: return "WAIT " + expression(1) + ";\n";
        case 7: return "PRINT " + expression(2) + ";\n";
        default:
            return "IF " + expression(1) + " " + compareOps[pick(6)] + " " + expression(1) +
                   " THEN\n" + block(depth - 1) + (pick(2) ? "ELSE\n" + block(depth - 1) : "") +
                   "ENDIF\n";
    }
}

std::string block(int depth) {
    std::string text;
    for (int i = pick(5); i > 0; --i) text += statement(depth);
    return text;
}

// Deletes, repeats or replaces a few characters.
void damage(std::string& text) {
    static const std::string symbols = "START;\"\\()=<>!@/ \n\t9a\xC3\xA9";
    for (int i = 1 + pick(4); i > 0 && !text.empty(); --i) {
        const std::size_t at = rng() % text.size();
        switch (pick(3)) {
            case 0: text.erase(at, 1 + static_cast<std::size_t>(pick(6))); break;
            case 1: text.insert(at, text.substr(at, static_cast<std::size_t>(pick(12)))); break;
            default: text[at] = symbols[rng() % symbols.size()]; break;
        }
    }
}

const char* broken(const std::string& source, const CompileResult& r, const Simulation& s) {
    if (r.valid() == r.diagnostics.hasErrors()) return "valid() disagrees with the errors";
    if (r.syntax != PhaseStatus::NotRun && r.lexical != PhaseStatus::Passed) return "phase order";
    if (r.semantic != PhaseStatus::NotRun && r.syntax != PhaseStatus::Passed) return "phase order";
    if (!r.valid() && (s.completed || !s.steps.empty())) return "an invalid program was executed";
    if (r.valid() && s.completed == s.diagnostics.hasErrors()) return "unclear end of the run";
    // Without IF every value is known, so nothing may fail at run time.
    if (r.valid() && source.find("IF") == std::string::npos && !s.completed)
        return "a run-time error was not found at compile time";
    for (const auto& d : r.diagnostics.items())
        if (d.line < 1 || d.column < 1 || d.message.empty()) return "bad error position";
    return nullptr;
}

} // namespace

int main(int argc, char** argv) {
    const int programs = argc > 1 ? std::atoi(argv[1]) : 100000;
    const unsigned seed = argc > 2 ? static_cast<unsigned>(std::atoi(argv[2])) : 1;
    rng.seed(seed);

    int valid = 0, finished = 0;
    for (int i = 0; i < programs; ++i) {
        std::string source = "START\n";
        if (pick(5))  // usually declare the four variables first
            for (char name = 'a'; name <= 'd'; ++name)
                source += std::string("INT ") + name + " = " + std::to_string(pick(9)) + ";\n";
        source += block(3) + "STOP\n";
        if (pick(3) == 0) damage(source);
        const CompileResult result = compile(source);
        const Simulation simulation = simulate(result);
        if (result.valid()) treeToText(buildTree(result.program));
        if (const char* problem = broken(source, result, simulation)) {
            std::printf("FAILED: %s\n%s\n", problem, source.c_str());
            return 1;
        }
        valid += result.valid();
        finished += simulation.completed;
    }
    std::printf("%d random programs passed (seed %u): %d valid, %d finished\n", programs, seed,
                valid, finished);
    return 0;
}
