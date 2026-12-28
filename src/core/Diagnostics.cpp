#include "Diagnostics.h"

#include <algorithm>

namespace robolang {

const char* toString(Severity severity) {
    if (severity == Severity::Error) return "Error";
    return "Warning";
}

const char* toString(Phase phase) {
    switch (phase) {
        case Phase::Lexical:  return "Lexical";
        case Phase::Syntax:   return "Syntax";
        case Phase::Semantic: return "Semantic";
        case Phase::Runtime:  return "Runtime";
    }
    return "";
}

std::string format(const Diagnostic& d) {
    std::string text = toString(d.phase);
    text += " ";
    text += toString(d.severity);
    text += " [" + d.code + "]";
    text += " line " + std::to_string(d.line);
    text += ", column " + std::to_string(d.column);
    text += ": " + d.message;
    return text;
}

void DiagnosticBag::error(Phase phase, const std::string& code, int line, int column, int length,
                          const std::string& message) {
    items_.push_back({Severity::Error, phase, code, message, line, column, length});
    errorCount_++;
}

void DiagnosticBag::warning(Phase phase, const std::string& code, int line, int column, int length,
                            const std::string& message) {
    items_.push_back({Severity::Warning, phase, code, message, line, column, length});
    warningCount_++;
}

// Tells the sort which message comes first.
static bool comesBefore(const Diagnostic& a, const Diagnostic& b) {
    if (a.line != b.line) return a.line < b.line;
    return a.column < b.column;
}

void DiagnosticBag::sortByPosition() {
    std::stable_sort(items_.begin(), items_.end(), comesBefore);
}

} // namespace robolang
