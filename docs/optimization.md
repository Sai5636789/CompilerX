# Optimization comparison

`compilerx compare file.cx [--runs N]` (default 5, max 50) compiles the
same emitted LLVM IR with clang at -O0/-O1/-O2/-O3 and runs each native
binary N times. Output is one JSON object, schema `compilerx.compare/1`:

- per level: measured compile time, binary size, asm size, median/min
  wall time (includes process startup), exit code, stdout
- `semantics_preserved`: stdout and exit code identical across levels

Methodology limits, stated in the JSON itself: short programs are
dominated by startup — use `examples/loop.cx` and more runs for deltas.
No perf counters are reported because `perf` is unavailable in this VM;
nothing is estimated or fabricated. Optimization itself is clang/LLVM's
pipeline on the emitted IR (LLVM C++ API headers are not installed here,
as labeled since Day 2); there is no custom LLVM pass yet.
