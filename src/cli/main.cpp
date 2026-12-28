// RoboLang console program.
// It reads a .robo file, compiles it and shows the result as text.
#include "../core/Compiler.h"
#include "../core/Simulator.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace robolang;

// The number this program gives back to the system when it ends.
enum ExitCode { kSuccess = 0, kCompileError = 1, kUsageError = 2, kRuntimeError = 3 };

static const char* kUsage =
    "RoboLang Compiler 1.0\n"
    "Usage: robolang <file.robo> [options]\n\n"
    "Options:\n"
    "  --tokens    show the token table (phase 1)\n"
    "  --ast       show the abstract syntax tree (phase 2)\n"
    "  --symbols   show the symbol table (phase 3)\n"
    "  --run       run a valid program in the 2D simulator\n"
    "  --all       show everything above\n"
    "  --help      show this help\n\n"
    "Exit codes: 0 valid, 1 compilation errors, 2 wrong usage, 3 runtime error\n";

// What the user asked for on the command line.
struct Options {
    std::string path;
    bool tokens = false;
    bool ast = false;
    bool symbols = false;
    bool run = false;
};

static void printHeading(const std::string& title) {
    std::cout << "\n" << title << "\n";
    std::cout << std::string(title.size(), '-') << "\n";
}

// std::setw(6) makes the next column 6 letters wide.
static void printTokens(const std::vector<Token>& tokens) {
    printHeading("TOKEN TABLE");
    std::cout << std::left;
    std::cout << std::setw(6) << "Line" << std::setw(6) << "Col" << std::setw(15) << "Type"
              << std::setw(13) << "Category" << "Lexeme\n";
    for (const Token& t : tokens) {
        std::cout << std::setw(6) << t.line << std::setw(6) << t.column
                  << std::setw(15) << tokenName(t.type)
                  << std::setw(13) << tokenCategory(t.type) << t.lexeme << "\n";
    }
}

static void printSymbols(const std::vector<Symbol>& symbols) {
    printHeading("SYMBOL TABLE");
    std::cout << std::left;
    std::cout << std::setw(16) << "Name" << std::setw(7) << "Type" << std::setw(7) << "Scope"
              << std::setw(7) << "Line" << std::setw(13) << "Value" << "Used\n";
    for (const Symbol& s : symbols) {
        std::string value = "unknown";
        if (s.value.known) value = std::to_string(s.value.value);
        std::cout << std::setw(16) << s.name << std::setw(7) << s.type
                  << std::setw(7) << s.scope << std::setw(7) << s.line
                  << std::setw(13) << value << (s.used ? "yes" : "no") << "\n";
    }
    if (symbols.empty()) std::cout << "(no variables)\n";
}

static std::vector<std::string> splitLines(const std::string& source) {
    std::vector<std::string> lines;
    std::istringstream stream(source);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::replace(line.begin(), line.end(), '\t', ' ');
        lines.push_back(line);
    }
    return lines;
}

// Prints every message, then the wrong line with ^^^ under the mistake.
static void printDiagnostics(const DiagnosticBag& diagnostics, const std::string& source) {
    std::vector<std::string> lines = splitLines(source);
    int lineCount = static_cast<int>(lines.size());

    for (const Diagnostic& d : diagnostics.items()) {
        std::cout << format(d) << "\n";
        if (d.line < 1 || d.line > lineCount) continue;
        std::cout << "    " << lines[d.line - 1] << "\n";
        std::cout << "    " << std::string(d.column - 1, ' ')
                  << std::string(std::max(1, d.length), '^') << "\n";
    }
}

// Moves a number one closer to its target.
static int stepTowards(int from, int to) {
    if (from < to) return from + 1;
    if (from > to) return from - 1;
    return from;
}

// Draws the path of the robot with letters.
static void printMap(const Simulation& simulation) {
    // Find the size of the map.
    long long minX = 0, maxX = 0, minY = 0, maxY = 0;
    for (const Step& s : simulation.steps) {
        minX = std::min(minX, s.x);
        maxX = std::max(maxX, s.x);
        minY = std::min(minY, s.y);
        maxY = std::max(maxY, s.y);
    }
    if (maxX - minX > 60 || maxY - minY > 40) {
        std::cout << "(the path is too large for a text map)\n";
        return;
    }

    // Start with a map full of dots.
    int width = static_cast<int>(maxX - minX) + 1;
    int height = static_cast<int>(maxY - minY) + 1;
    std::vector<std::string> map(height, std::string(width, '.'));

    // The start point (0, 0) on the map. Row 0 is the top, so y is turned around.
    int startColumn = static_cast<int>(-minX);
    int startRow = static_cast<int>(maxY);

    // Walk along the path and leave a '*' on every cell.
    int column = startColumn;
    int row = startRow;
    Heading heading = Heading::North;
    for (const Step& s : simulation.steps) {
        int nextColumn = static_cast<int>(s.x - minX);
        int nextRow = static_cast<int>(maxY - s.y);
        while (column != nextColumn || row != nextRow) {
            map[row][column] = '*';
            column = stepTowards(column, nextColumn);
            row = stepTowards(row, nextRow);
        }
        heading = s.heading;
    }

    char robot = '^';
    if (heading == Heading::East) robot = '>';
    if (heading == Heading::South) robot = 'v';
    if (heading == Heading::West) robot = '<';
    map[startRow][startColumn] = 'S';
    map[row][column] = robot;

    std::cout << "\nMap (S = start, * = path, ^ > v < = robot):\n";
    for (const std::string& line : map) {
        std::cout << "  ";
        for (char cell : line) std::cout << cell << ' ';
        std::cout << "\n";
    }
}

// Runs the robot and prints every step.
static int runProgram(const CompileResult& compiled, const std::string& source) {
    Simulation simulation = simulate(compiled);
    printHeading("SIMULATION");
    std::cout << "Start at (0, 0) facing North\n";

    int number = 0;
    for (const Step& s : simulation.steps) {
        number++;
        std::cout << std::right << std::setw(3) << number << ". ";
        if (s.kind == StepKind::Print) {
            std::cout << "Output: " << s.text << "\n";
        } else {
            std::cout << std::left << std::setw(34) << s.text
                      << "position (" << s.x << ", " << s.y << ")\n";
        }
    }

    printMap(simulation);
    std::cout << "\nDistance: " << simulation.distance << " cells, waiting: "
              << simulation.waited << " s\n";

    if (!simulation.completed) {
        printDiagnostics(simulation.diagnostics, source);
        return kRuntimeError;
    }
    std::cout << "Program finished.\n";
    return kSuccess;
}

// Compiles the program and prints what the user asked for.
static int compileAndShow(const Options& options, const std::string& source) {
    CompileResult result = compile(source);

    if (options.tokens) printTokens(result.tokens);
    if (options.ast && result.syntax == PhaseStatus::Passed) {
        printHeading("ABSTRACT SYNTAX TREE");
        std::cout << treeToText(buildTree(result.program));
    }
    if (options.symbols && result.semantic != PhaseStatus::NotRun) {
        printSymbols(result.symbols.symbols());
    }

    printHeading("COMPILATION RESULT");
    std::cout << "Lexical analysis : " << toString(result.lexical) << "\n";
    std::cout << "Syntax analysis  : " << toString(result.syntax) << "\n";
    std::cout << "Semantic analysis: " << toString(result.semantic) << "\n\n";
    printDiagnostics(result.diagnostics, source);

    std::cout << (result.valid() ? "VALID PROGRAM" : "COMPILATION FAILED");
    std::cout << " (" << result.diagnostics.errorCount() << " errors, "
              << result.diagnostics.warningCount() << " warnings)\n";

    if (!result.valid()) return kCompileError;
    if (options.run) return runProgram(result, source);
    return kSuccess;
}

int main(int argc, char** argv) {
    // 1. Read the options.
    Options options;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--tokens") {
            options.tokens = true;
        } else if (arg == "--ast") {
            options.ast = true;
        } else if (arg == "--symbols") {
            options.symbols = true;
        } else if (arg == "--run") {
            options.run = true;
        } else if (arg == "--all") {
            options.tokens = true;
            options.ast = true;
            options.symbols = true;
            options.run = true;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << kUsage;
            return kSuccess;
        } else if (arg.substr(0, 2) == "--" || !options.path.empty()) {
            // An unknown option, or a second file name.
            std::cerr << "Unexpected argument: " << arg << "\n\n" << kUsage;
            return kUsageError;
        } else {
            options.path = arg;
        }
    }
    if (options.path.empty()) {
        std::cerr << kUsage;
        return kUsageError;
    }

    // 2. Read the whole file.
    std::ifstream file(options.path, std::ios::binary);
    if (!file) {
        std::cerr << "Cannot open file: " << options.path << "\n";
        return kUsageError;
    }
    std::stringstream content;
    content << file.rdbuf();

    // 3. Compile it and show the result.
    return compileAndShow(options, content.str());
}
