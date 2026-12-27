# Progress
## Day 1 (2026-12-25) — done locally, not pushed
Env: x86_64 Linux VM (not ARM64 Mac VM), g++ 13.3, CMake 3.28, clang 23 present; flex/bison/rustc absent (no install attempted without sudo). Hand-written lexer + recursive-descent parser implementing CX spec; lexer.l/parser.y included for Flex/Bison migration. AST nodes, JSON + tree printer, diagnostics with caret, CLI tokens/ast/check, CTest frontend tests, factorial/fibonacci examples, language spec.
Next Day 2: semantic analysis + LLVM IR/native codegen.

## Day 2 (2026-12-26) — done locally, not pushed
Semantic analysis: scoped symbol tables, shadowing, duplicate/undefined detection, type checking (vars/params/returns/conditions/operators/calls/print), return-path analysis.
Codegen: genuine LLVM IR emitted textually (LLVM C++ API headers not installed in VM — honest label), compiled/optimized to native x86-64 ELF via clang 23 (LLVM optimizer+codegen). CLI: check (parse+typecheck), ir, asm, compile -O0..-O3 -o, run (5s timeout, fork/exec, no shell).
Runtime semantics: div/mod-by-zero traps with message + exit 1; INT64_MIN/-1 wraps; &&/|| short-circuit (phi nodes); print int/bool.
Verified: CTest 3/3 (frontend, semantic_codegen, e2e). factorial(10)=3628800, fib(15)=610 native ELF, div0 trap, short-circuit avoids trap.
Next Day 3: observability (eBPF capability check / strace fallback labeled).
