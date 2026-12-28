// Runs the three phases one after another.
// The console program and the desktop program only need compile().
#pragma once
#include "Ast.h"
#include "Diagnostics.h"
#include "SymbolTable.h"
#include "Token.h"

#include <string>
#include <vector>

namespace robolang {

enum class PhaseStatus { NotRun, Passed, Failed };
const char* toString(PhaseStatus status);

// Everything the compiler found out about a program.
struct CompileResult {
    std::vector<Token> tokens;  // from phase 1
    Program program;            // from phase 2
    SymbolTable symbols;        // from phase 3
    DiagnosticBag diagnostics;  // errors and warnings of all phases

    PhaseStatus lexical = PhaseStatus::NotRun;
    PhaseStatus syntax = PhaseStatus::NotRun;
    PhaseStatus semantic = PhaseStatus::NotRun;

    // Phase 3 only runs when phases 1 and 2 were fine.
    bool valid() const { return semantic == PhaseStatus::Passed; }
};

CompileResult compile(const std::string& source);

} // namespace robolang
