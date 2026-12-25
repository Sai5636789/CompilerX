# CompilerX
CX language compiler + Linux observability (5-day build). Day 1: frontend.

```bash
cmake -S . -B build && cmake --build build
./build/compilerx tokens examples/factorial.cx
./build/compilerx ast examples/factorial.cx [--json]
./build/compilerx check examples/factorial.cx
ctest --test-dir build
```
Honest status: flex/bison absent in build VM, so lexer/parser are hand-written C++ implementing the same grammar (specs in compiler/lexer/lexer.l, compiler/parser/parser.y). No LLVM/eBPF yet — Day 2/3.
