#include "Compiler.h"

#include "Lexer.h"
#include "Parser.h"
#include "SemanticAnalyzer.h"

namespace robolang {

const char* toString(PhaseStatus status) {
    switch (status) {
        case PhaseStatus::NotRun: return "NOT RUN";
        case PhaseStatus::Passed: return "PASSED";
        case PhaseStatus::Failed: return "FAILED";
    }
    return "";
}

CompileResult compile(const std::string& source) {
    CompileResult result;

    // Phase 1: text -> tokens
    Lexer lexer(source, result.diagnostics);
    result.tokens = lexer.tokenize();
    if (result.diagnostics.hasErrors()) {
        result.lexical = PhaseStatus::Failed;
        return result;
    }
    result.lexical = PhaseStatus::Passed;

    // Phase 2: tokens -> syntax tree
    Parser parser(result.tokens, result.diagnostics);
    Program program = parser.parse();
    if (result.diagnostics.hasErrors()) {
        result.syntax = PhaseStatus::Failed;
        return result;  // the tree may have holes, so we do not keep it
    }
    result.syntax = PhaseStatus::Passed;
    result.program = std::move(program);

    // Phase 3: check the meaning
    SemanticAnalyzer analyzer(result.symbols, result.diagnostics);
    analyzer.analyze(result.program);
    if (result.diagnostics.hasErrors()) {
        result.semantic = PhaseStatus::Failed;
    } else {
        result.semantic = PhaseStatus::Passed;
    }
    return result;
}

} // namespace robolang
