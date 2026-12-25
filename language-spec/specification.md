# CX Language Specification (Day 1)

Types: `int` (signed 64-bit, wrapping two's-complement overflow — defined, not UB), `bool`, `void` (return only). Division/modulo by zero is a runtime error (Day 2 runtime traps with message, exit nonzero); `INT64_MIN / -1` wraps to INT64_MIN. `&&`/`||` short-circuit. Lexical scope, shadowing allowed in nested blocks (enforced Day 2). Functions, params, recursion, if/else, while, let, assignment, return, `print` builtin (int/bool). Precedence: || < && < ==/!= < comparisons < +- < */% < unary. Comments `//`.
