// RoboLang test suite. No external test framework is needed.
//   robolang_tests                 run all tests
//   robolang_tests --matrix FILE   also write the test-case matrix as Markdown
#include "../src/core/Compiler.h"
#include "../src/core/Simulator.h"

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace robolang;

namespace {

struct TestCase {
    std::string id;
    std::string title;
    std::string source;
    std::string expected;
};

// Wraps statements in START / STOP. The statements begin on line 2.
std::string program(const std::string& body) { return "START\n" + body + "\nSTOP\n"; }

std::string repeat(const std::string& text, int count) {
    std::string out;
    for (int i = 0; i < count; ++i) out += text;
    return out;
}

// "valid" or a list such as "M001@2:14 W002@3:5"
std::string diagnosticsOf(const std::string& source) {
    std::string out;
    const CompileResult result = compile(source);
    for (const auto& d : result.diagnostics.items())
        out += (out.empty() ? "" : " ") + d.code + "@" + std::to_string(d.line) + ":" +
               std::to_string(d.column);
    return out.empty() ? "valid" : out;
}

std::string tokensOf(const std::string& source) {
    std::string out;
    const CompileResult result = compile(source);
    for (const auto& t : result.tokens)
        out += (out.empty() ? "" : " ") + std::string(tokenName(t.type)) + "@" +
               std::to_string(t.line) + ":" + std::to_string(t.column);
    return out;
}

// Compact form of the tree: "Print(Binary +(Integer 2, Integer 3))"
std::string shape(const TreeNode& node) {
    std::string out = node.label;
    if (node.children.empty()) return out;
    out += "(";
    for (std::size_t i = 0; i < node.children.size(); ++i)
        out += (i ? ", " : "") + shape(node.children[i]);
    return out + ")";
}

std::string treeOf(const std::string& source) { return shape(buildTree(compile(source).program)); }

std::string symbolsOf(const std::string& source) {
    std::string out;
    const CompileResult result = compile(source);
    for (const auto& s : result.symbols.symbols())
        out += (out.empty() ? "" : "; ") + s.name + " " + s.type + " scope " +
               std::to_string(s.scope) + " line " + std::to_string(s.line) + " = " +
               (s.value.known ? std::to_string(s.value.value) : "unknown");
    return out;
}

// Printed output followed by the final robot state or the runtime error.
std::string runOf(const std::string& source) {
    const Simulation sim = simulate(compile(source));
    std::string out;
    for (const auto& s : sim.steps)
        if (s.kind == StepKind::Print) out += "[" + s.text + "] ";
    if (!sim.diagnostics.items().empty()) return out + sim.diagnostics.items()[0].code;
    if (!sim.completed) return out + "not run";
    const Step last = sim.steps.empty() ? Step{StepKind::Wait, 0, 0, 0, Heading::North, 0, ""}
                                        : sim.steps.back();
    return out + "(" + std::to_string(last.x) + ", " + std::to_string(last.y) + ") " +
           toString(last.heading);
}

struct Group {
    std::string name;
    std::string (*actual)(const std::string&);
    std::vector<TestCase> cases;
};

std::vector<Group> allTests() {
    return {
        {"Lexer: tokens", tokensOf, {
            {"LT-01", "Keywords, number, semicolon", "MOVE FORWARD 5;",
             "MOVE@1:1 FORWARD@1:6 INTEGER@1:14 SEMICOLON@1:15 END_OF_FILE@1:16"},
            {"LT-02", "One- and two-character operators", "= == ! != < <= > >=",
             "ASSIGN@1:1 EQUAL@1:3 NOT_EQUAL@1:8 LESS@1:11 LESS_EQUAL@1:13 GREATER@1:16 "
             "GREATER_EQUAL@1:18 END_OF_FILE@1:20"},
            {"LT-03", "Comments are skipped", "// note\n5 / 2 // end",
             "INTEGER@2:1 SLASH@2:3 INTEGER@2:5 END_OF_FILE@2:13"},
            {"LT-04", "Windows line endings", "START\r\nSTOP\r\n",
             "START@1:1 STOP@2:1 END_OF_FILE@3:1"},
            {"LT-05", "Keywords are case-sensitive", "Move _a1",
             "IDENTIFIER@1:1 IDENTIFIER@1:6 END_OF_FILE@1:9"},
            {"LT-06", "UTF-8 text counts characters", "\"\xC3\xA9\xC3\xA9\" 1",
             "STRING@1:1 INTEGER@1:6 END_OF_FILE@1:7"},
            {"LT-07", "Byte order mark is ignored", "\xEF\xBB\xBFSTART",
             "START@1:1 END_OF_FILE@1:6"},
            {"LT-08", "Empty source", "", "END_OF_FILE@1:1"},
        }},
        {"Lexer: errors", diagnosticsOf, {
            {"LE-01", "Invalid character", program("INT a = 5 @ 2;"), "L001@2:11"},
            {"LE-02", "Single '!'", program("!"), "L001@2:1"},
            {"LE-03", "Unterminated string", program("PRINT \"abc;"), "L002@2:7"},
            {"LE-04", "Malformed number", program("WAIT 12ab;"), "L003@2:6"},
            {"LE-05", "Decimal number", program("WAIT 2.5;"), "L003@2:6"},
            {"LE-06", "Integer too large", program("WAIT 2147483648;"), "L004@2:6"},
            {"LE-07", "Largest integer is accepted", program("WAIT 2147483647;"), "valid"},
            {"LE-08", "Invalid escape sequence", program("PRINT \"a\\q\";"), "L005@2:9"},
            {"LE-09", "Several errors in one run", program("$\n#"), "L001@2:1 L001@3:1"},
            {"LE-10", "Multi-byte character reported once", program("\xE2\x82\xAC"), "L001@2:1"},
        }},
        {"Parser: tree", treeOf, {
            {"PT-01", "Multiplication before addition", program("PRINT 2 + 3 * 4;"),
             "Program(Print(Binary +(Integer 2, Binary *(Integer 3, Integer 4))))"},
            {"PT-02", "Subtraction is left-associative", program("PRINT 9 - 4 - 3;"),
             "Program(Print(Binary -(Binary -(Integer 9, Integer 4), Integer 3)))"},
            {"PT-03", "Parentheses change the order", program("PRINT (2 + 3) * 4;"),
             "Program(Print(Binary *(Binary +(Integer 2, Integer 3), Integer 4)))"},
            {"PT-04", "Unary minus", program("PRINT -2 * 3;"),
             "Program(Print(Binary *(Negate -(Integer 2), Integer 3)))"},
            {"PT-05", "All movement forms", program("MOVE BACKWARD 1; TURN LEFT; TURN RIGHT;"),
             "Program(Move BACKWARD(Integer 1), Turn LEFT, Turn RIGHT)"},
            {"PT-06", "IF with ELSE", program("IF 1 < 2 THEN WAIT 1; ELSE WAIT 2; ENDIF"),
             "Program(If(Condition <(Integer 1, Integer 2), Then(Wait(Integer 1)), "
             "Else(Wait(Integer 2))))"},
            {"PT-07", "Empty program", "START STOP", "Program"},
        }},
        {"Parser: errors", diagnosticsOf, {
            {"PE-01", "Missing semicolon", program("WAIT 2\nTURN LEFT;"), "S002@2:7"},
            {"PE-02", "Missing START", "WAIT 1;\nSTOP", "S003@1:1"},
            {"PE-03", "Missing STOP", "START\nWAIT 1;", "S004@2:8"},
            {"PE-04", "Text after STOP", "START\nSTOP\nWAIT 1;", "S005@3:1"},
            {"PE-05", "Wrong direction after MOVE", program("MOVE LEFT 5;"), "S001@2:6"},
            {"PE-06", "Missing direction after TURN", program("TURN;"), "S001@2:5"},
            {"PE-07", "Lower-case keyword", program("move FORWARD 5;"), "S006@2:1"},
            {"PE-08", "Missing expression", program("INT a = ;"), "S001@2:9"},
            {"PE-09", "Missing closing parenthesis", program("PRINT (1 + 2;"), "S001@2:13"},
            {"PE-10", "Missing ENDIF", program("IF 1 < 2 THEN\nWAIT 1;"), "S007@4:1"},
            {"PE-11", "Missing THEN", program("IF 1 < 2\nWAIT 1;\nENDIF"), "S001@3:1"},
            {"PE-12", "Condition without comparison", program("IF 1 THEN\nWAIT 1;\nENDIF"),
             "S001@2:6"},
            {"PE-13", "ENDIF without IF", program("ENDIF\nWAIT 1;"), "S006@2:1"},
            {"PE-14", "Recovery finds later errors", program("MOVE 5;\nWAIT 1;\nTURN 2;"),
             "S001@2:6 S001@4:6"},
            {"PE-15", "Keyword used as a name", program("INT MOVE = 1;"), "S001@2:5"},
            {"PE-16", "Empty source", "", "S003@1:1 S004@1:1"},
            {"PE-17", "Very deep nesting is rejected",
             program("PRINT " + repeat("(", 5000) + "1" + repeat(")", 5000) + ";"), "S008@2:207"},
            {"PE-18", "Very long expression is rejected",
             program("PRINT 1" + repeat("+1", 5000) + ";"), "S008@2:2008"},
        }},
        {"Semantic analysis", diagnosticsOf, {
            {"SE-01", "Proposal example is valid",
             program("INT steps = 5;\nMOVE FORWARD steps;\nTURN RIGHT;\nWAIT 2;\n"
                     "PRINT \"Robot instructions accepted\";"), "valid"},
            {"SE-02", "Undeclared variable", program("MOVE FORWARD steps;"), "M001@2:14"},
            {"SE-03", "Assignment before declaration", program("a = 1;"), "M001@2:1"},
            {"SE-04", "Variable used in its own declaration", program("INT a = a;\nPRINT a;"),
             "M001@2:9"},
            {"SE-05", "Duplicate declaration", program("INT a = 1;\nINT a = 2;\nPRINT a;"),
             "M002@3:5"},
            {"SE-06", "String assigned to INT", program("INT a = \"x\";\nPRINT a;"), "M003@2:9"},
            {"SE-07", "String in arithmetic", program("PRINT 1 + \"x\";"), "M003@2:9"},
            {"SE-08", "String as distance", program("MOVE FORWARD \"x\";"), "M003@2:14"},
            {"SE-09", "Zero distance", program("MOVE FORWARD 0;"), "M004@2:14"},
            {"SE-10", "Negative distance through a variable",
             program("INT a = 2;\na = a - 5;\nMOVE BACKWARD a;"), "M004@4:15"},
            {"SE-11", "Negative waiting time", program("WAIT -1;"), "M005@2:6"},
            {"SE-12", "Division by zero", program("INT z = 0;\nPRINT 4 / z;"), "M006@3:9"},
            {"SE-13", "Arithmetic overflow", program("PRINT 2147483647 + 1;"), "M007@2:18"},
            {"SE-14", "Unused variable is a warning", program("INT a = 1;"), "W002@2:5"},
            {"SE-15", "Value depends on an IF",
             program("INT a = 1;\nIF a > 0 THEN a = 2; ENDIF\nMOVE FORWARD a;"), "W001@4:14"},
            {"SE-16", "Same value in both branches stays known",
             program("INT a = 1;\nIF a > 0 THEN a = 0; ELSE a = 0; ENDIF\nWAIT a;"),
             "M005@4:6"},
            {"SE-17", "Guarded value is only a warning",
             program("INT n = 0;\nIF n > 0 THEN MOVE FORWARD n; ENDIF"), "W003@3:28"},
            {"SE-18", "Variable declared in IF is local",
             program("IF 1 < 2 THEN INT a = 1; PRINT a; ENDIF\nPRINT a;"), "M001@3:7"},
            {"SE-19", "Outer name cannot be declared again in IF",
             program("INT a = 1;\nIF a < 2 THEN INT a = 2; ENDIF"), "M002@3:19"},
            {"SE-20", "Same name in separate blocks",
             program("IF 1 < 2 THEN INT a = 1; PRINT a; ELSE INT a = 2; PRINT a; ENDIF"),
             "valid"},
            {"SE-21", "String in a condition", program("IF \"a\" == 1 THEN ENDIF"), "M003@2:4"},
            {"SE-22", "One mistake gives one message", program("MOVE FORWARD a + 1 * 2;"),
             "M001@2:14"},
        }},
        {"Symbol table", symbolsOf, {
            {"ST-01", "Name, type, scope, line and value",
             program("INT a = 2 * 3;\nINT b = a + 1;"),
             "a INT scope 0 line 2 = 6; b INT scope 0 line 3 = 7"},
            {"ST-02", "Local scope and unknown value",
             program("INT a = 1;\nIF a > 0 THEN\nINT b = 2;\na = b;\nENDIF"),
             "a INT scope 0 line 2 = unknown; b INT scope 1 line 4 = 2"},
        }},
        {"Simulator", runOf, {
            {"SM-01", "Turns and both directions",
             program("MOVE FORWARD 3; TURN RIGHT; MOVE FORWARD 2; TURN RIGHT; MOVE BACKWARD 1;"),
             "(2, 4) South"},
            {"SM-02", "Arithmetic and output", program("PRINT 7 / 2; PRINT -7 / 2; PRINT \"a\\tb\";"),
             "[3] [-3] [a\tb] (0, 0) North"},
            {"SM-03", "THEN branch", program("IF 2 >= 2 THEN PRINT 1; ELSE PRINT 2; ENDIF"),
             "[1] (0, 0) North"},
            {"SM-04", "ELSE branch", program("IF 2 != 2 THEN PRINT 1; ELSE PRINT 2; ENDIF"),
             "[2] (0, 0) North"},
            {"SM-05", "Invalid program never runs", program("MOVE FORWARD 1; MOVE FORWARD 0;"),
             "not run"},
            {"SM-06", "Runtime check of an unknown distance",
             program("INT a = 5; IF a > 3 THEN a = 0; ENDIF PRINT a; MOVE FORWARD a;"),
             "[0] R001"},
            {"SM-07", "Runtime division by zero",
             program("INT a = 5; IF a > 3 THEN a = 0; ENDIF PRINT 1 / a;"), "R002"},
            {"SM-08", "Runtime overflow",
             program("INT a = 5; IF a > 3 THEN a = 2147483647; ENDIF PRINT a + 1;"), "R003"},
        }},
    };
}

// Makes a source readable inside one Markdown table cell.
std::string cell(const std::string& text) {
    std::string out;
    for (char c : text) {
        if (c == '\n') out += " \xE2\x86\xB5 ";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c == '|') out += "\\|";
        else out += c;
    }
    if (out.size() > 130) out = out.substr(0, 60) + " ...";
    return out.empty() ? "(empty)" : "`` " + out + " ``";
}

} // namespace

int main(int argc, char** argv) {
    std::ofstream matrix;
    if (argc == 3 && std::string(argv[1]) == "--matrix") {
        matrix.open(argv[2], std::ios::binary);
        if (!matrix) {
            std::cerr << "Cannot write " << argv[2] << "\n";
            return 2;
        }
        matrix << "# RoboLang Test-Case Matrix\n\nGenerated by `robolang_tests --matrix`. "
                  "Diagnostics are written as `CODE@line:column`.\n";
    }
    int passed = 0, failed = 0;
    for (const auto& group : allTests()) {
        int groupPassed = 0;
        if (matrix.is_open())
            matrix << "\n## " << group.name
                   << "\n\n| ID | Test case | Input | Expected | Actual | Result |\n"
                      "|---|---|---|---|---|---|\n";
        for (const auto& test : group.cases) {
            const std::string actual = group.actual(test.source);
            const bool ok = actual == test.expected;
            ok ? (++passed, ++groupPassed) : ++failed;
            if (!ok)
                std::cout << "FAIL " << test.id << " " << test.title << "\n  expected: "
                          << test.expected << "\n  actual:   " << actual << "\n";
            if (matrix.is_open())
                matrix << "| " << test.id << " | " << test.title << " | " << cell(test.source)
                       << " | " << cell(test.expected) << " | " << cell(actual) << " | "
                       << (ok ? "Pass" : "FAIL") << " |\n";
        }
        std::cout << group.name << ": " << groupPassed << "/" << group.cases.size() << "\n";
    }
    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    if (matrix.is_open()) matrix << "\n**Total: " << passed << " passed, " << failed << " failed**\n";
    return failed == 0 ? 0 : 1;
}
