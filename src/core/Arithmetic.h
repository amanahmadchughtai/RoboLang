// Simple maths used by the semantic analyzer and the simulator.
// Every answer is checked, because an INT has a smallest and a largest value.
#pragma once
#include <climits>
#include <string>

namespace robolang {

enum class ArithmeticStatus { Ok, Overflow, DivisionByZero };

// Works out "a op b". The answer is stored in `result` when the status is Ok.
inline ArithmeticStatus calculate(char op, int a, int b, int& result) {
    // long long is bigger than int, so the answer always fits while we check it.
    long long first = a;
    long long second = b;
    long long answer = 0;

    if (op == '+') answer = first + second;
    if (op == '-') answer = first - second;
    if (op == '*') answer = first * second;
    if (op == '/') {
        if (second == 0) return ArithmeticStatus::DivisionByZero;
        answer = first / second;
    }

    if (answer > INT_MAX || answer < INT_MIN) return ArithmeticStatus::Overflow;
    result = static_cast<int>(answer);
    return ArithmeticStatus::Ok;
}

// Works out a condition such as "a < b".
inline bool compare(const std::string& op, int a, int b) {
    if (op == "==") return a == b;
    if (op == "!=") return a != b;
    if (op == "<") return a < b;
    if (op == "<=") return a <= b;
    if (op == ">") return a > b;
    return a >= b;
}

} // namespace robolang
