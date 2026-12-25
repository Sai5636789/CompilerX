# Progress
## Day 1 (2026-12-25) — done locally, not pushed
Env: x86_64 Linux VM (not ARM64 Mac VM), g++ 13.3, CMake 3.28, clang 23 present; flex/bison/rustc absent (no install attempted without sudo). Hand-written lexer + recursive-descent parser implementing CX spec; lexer.l/parser.y included for Flex/Bison migration. AST nodes, JSON + tree printer, diagnostics with caret, CLI tokens/ast/check, CTest frontend tests, factorial/fibonacci examples, language spec.
Next Day 2: semantic analysis + LLVM IR/native codegen.
