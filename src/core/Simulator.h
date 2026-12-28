// The simulator runs a correct program and writes down every step of the robot.
// The robot starts at (0, 0) and looks north. Going north makes y bigger.
#pragma once
#include "Compiler.h"

#include <string>
#include <vector>

namespace robolang {

// In clockwise order, so turning right means going to the next one.
enum class Heading { North, East, South, West };
const char* toString(Heading heading);

enum class StepKind { Move, Turn, Wait, Print };

// One thing the robot did.
struct Step {
    StepKind kind;
    int line;          // line of the instruction in the program
    long long x;       // where the robot is after this step
    long long y;
    Heading heading;   // where the robot looks after this step
    int amount;        // cells moved or seconds waited
    std::string text;  // description, or the printed text
};

struct Simulation {
    std::vector<Step> steps;
    DiagnosticBag diagnostics;  // at most one runtime error
    long long distance = 0;     // all cells together
    long long waited = 0;       // all seconds together
    bool completed = false;     // true when the program reached STOP
};

// Gives an empty simulation when the program has errors.
Simulation simulate(const CompileResult& compiled);

} // namespace robolang
