// RoboLang console program.
// It reads a .robo file, compiles it and shows the result as text.
#include "../core/Compiler.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>

// The number this program gives back when it ends.
static const int SUCCESS = 0, COMPILE_ERROR = 1, USAGE_ERROR = 2, RUNTIME_ERROR = 3;

static const char* USAGE =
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

static void printHeading(const string& title) {
    cout << "\n" << title << "\n" << string(title.size(), '-') << "\n" << left;
}

// setw(6) makes the next column 6 letters wide.
static void printTokens(const vector<Token>& tokens) {
    printHeading("TOKEN TABLE");
    cout << setw(6) << "Line" << setw(6) << "Col" << setw(15) << "Type" << setw(13) << "Category"
         << "Lexeme\n";
    for (const Token& t : tokens) {
        cout << setw(6) << t.line << setw(6) << t.column << setw(15) << t.type << setw(13)
             << tokenCategory(t.type) << t.lexeme << "\n";
    }
}

static void printSymbols(const vector<Symbol>& symbols) {
    printHeading("SYMBOL TABLE");
    cout << setw(16) << "Name" << setw(7) << "Type" << setw(7) << "Scope" << setw(7) << "Line"
         << setw(13) << "Value" << "Used\n";
    for (const Symbol& s : symbols) {
        string value = s.value.known ? to_string(s.value.number) : "unknown";
        cout << setw(16) << s.name << setw(7) << "INT" << setw(7) << s.scope << setw(7) << s.line
             << setw(13) << value << (s.used ? "yes" : "no") << "\n";
    }
    if (symbols.empty()) cout << "(no variables)\n";
}

// Prints every message, then the wrong line with ^^^ under the mistake.
static void printProblems(const vector<Diagnostic>& problems, const string& source) {
    vector<string> lines;
    istringstream stream(source);
    string text;
    while (getline(stream, text)) {
        if (!text.empty() && text.back() == '\r') text.pop_back();
        replace(text.begin(), text.end(), '\t', ' ');
        lines.push_back(text);
    }
    for (const Diagnostic& d : problems) {
        cout << format(d) << "\n";
        if (d.line > static_cast<int>(lines.size())) continue;
        cout << "    " << lines[d.line - 1] << "\n";
        cout << "    " << string(d.column - 1, ' ') << string(d.length, '^') << "\n";
    }
}

// Draws the path of the robot with letters.
static void printMap(const vector<Step>& steps) {
    long long minX = 0, maxX = 0, minY = 0, maxY = 0;
    for (const Step& s : steps) {
        minX = min(minX, s.x);
        maxX = max(maxX, s.x);
        minY = min(minY, s.y);
        maxY = max(maxY, s.y);
    }
    if (maxX - minX > 60 || maxY - minY > 40) {
        cout << "(the path is too large for a text map)\n";
        return;
    }

    // Start with a map full of dots. Row 0 is the top, so y is turned around.
    vector<string> map(maxY - minY + 1, string(maxX - minX + 1, '.'));
    long long x = 0, y = 0;
    int heading = 0;
    for (const Step& s : steps) {
        while (x != s.x || y != s.y) {  // walk one cell at a time and leave a '*'
            map[maxY - y][x - minX] = '*';
            if (x != s.x) x += x < s.x ? 1 : -1;
            else y += y < s.y ? 1 : -1;
        }
        heading = s.heading;
    }
    map[maxY][-minX] = 'S';
    map[maxY - y][x - minX] = "^>v<"[heading];

    cout << "\nMap (S = start, * = path, ^ > v < = robot):\n";
    for (const string& row : map) {
        cout << "  ";
        for (char cell : row) cout << cell << ' ';
        cout << "\n";
    }
}

// Runs the robot and prints every step.
static int runProgram(const CompileResult& compiled, const string& source) {
    Simulation simulation = simulate(compiled);
    printHeading("SIMULATION");
    cout << "Start at (0, 0) facing North\n";
    int number = 0;
    for (const Step& s : simulation.steps) {
        number++;
        cout << right << setw(3) << number << ". " << left;
        if (s.kind == "PRINT") cout << "Output: " << s.text << "\n";
        else cout << setw(34) << s.text << "position (" << s.x << ", " << s.y << ")\n";
    }
    printMap(simulation.steps);
    cout << "\nDistance: " << simulation.distance << " cells, waiting: " << simulation.waited << " s\n";

    if (!simulation.completed) {
        printProblems(simulation.diagnostics, source);
        return RUNTIME_ERROR;
    }
    cout << "Program finished.\n";
    return SUCCESS;
}

int main(int argc, char** argv) {
    // 1. Read the options and the file name.
    static const set<string> known = {"--tokens", "--ast", "--symbols", "--run", "--all"};
    set<string> options;
    string path;
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            cout << USAGE;
            return SUCCESS;
        }
        if (known.count(arg)) {
            options.insert(arg);
        } else if (arg.substr(0, 2) == "--" || path != "") {  // unknown, or a second file
            cerr << "Unexpected argument: " << arg << "\n\n" << USAGE;
            return USAGE_ERROR;
        } else {
            path = arg;
        }
    }
    if (path == "") {
        cerr << USAGE;
        return USAGE_ERROR;
    }
    if (options.count("--all")) options = known;

    // 2. Read the whole file.
    ifstream file(path, ios::binary);
    if (!file) {
        cerr << "Cannot open file: " << path << "\n";
        return USAGE_ERROR;
    }
    stringstream content;
    content << file.rdbuf();
    string source = content.str();

    // 3. Compile it and show the result.
    CompileResult result = compile(source);
    if (options.count("--tokens")) printTokens(result.tokens);
    if (options.count("--ast") && result.syntax == "PASSED") {
        printHeading("ABSTRACT SYNTAX TREE");
        cout << treeToText(buildTree(result.program));
    }
    if (options.count("--symbols") && result.semantic != "NOT RUN") printSymbols(result.symbols);

    printHeading("COMPILATION RESULT");
    cout << "Lexical analysis : " << result.lexical << "\n";
    cout << "Syntax analysis  : " << result.syntax << "\n";
    cout << "Semantic analysis: " << result.semantic << "\n\n";
    printProblems(result.diagnostics, source);

    int errors = countErrors(result.diagnostics);
    cout << (result.valid() ? "VALID PROGRAM" : "COMPILATION FAILED") << " (" << errors
         << " errors, " << result.diagnostics.size() - errors << " warnings)\n";
    if (!result.valid()) return COMPILE_ERROR;
    return options.count("--run") ? runProgram(result, source) : SUCCESS;
}
