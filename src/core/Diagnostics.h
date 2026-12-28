// A diagnostic is one message for the user: an error or a warning.
// All phases put their messages in the same DiagnosticBag.
#pragma once
#include <string>
#include <vector>

namespace robolang {

enum class Severity { Error, Warning };
enum class Phase { Lexical, Syntax, Semantic, Runtime };

struct Diagnostic {
    Severity severity;
    Phase phase;          // the phase that found the problem
    std::string code;     // short code, for example "L001"
    std::string message;
    int line;             // the first line is 1
    int column;           // the first column is 1
    int length;           // how many characters to underline
};

const char* toString(Severity severity);
const char* toString(Phase phase);

// Makes one line of text: "Semantic Error [M001] line 3, column 5: ..."
std::string format(const Diagnostic& diagnostic);

// The list of all messages.
class DiagnosticBag {
public:
    void error(Phase phase, const std::string& code, int line, int column, int length,
               const std::string& message);
    void warning(Phase phase, const std::string& code, int line, int column, int length,
                 const std::string& message);

    bool hasErrors() const { return errorCount_ > 0; }
    int errorCount() const { return errorCount_; }
    int warningCount() const { return warningCount_; }
    const std::vector<Diagnostic>& items() const { return items_; }

    void sortByPosition();  // the first line of the program comes first

private:
    std::vector<Diagnostic> items_;
    int errorCount_ = 0;
    int warningCount_ = 0;
};

} // namespace robolang
