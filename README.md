# CompilerX

CX language compiler + Linux observability. CX is statically typed
(`int` i64 wrapping, `bool`, `void` return-only) with functions,
recursion, lexical scope, if/else, while and a `print` builtin.
See `language-spec/specification.md`.

```bash
cmake -S . -B build && cmake --build build
./build/compilerx check examples/factorial.cx
./build/compilerx ir examples/factorial.cx
./build/compilerx compile examples/factorial.cx -O2 -o factorial && ./factorial  # 3628800
./build/compilerx run examples/fibonacci.cx  # 610
ctest --test-dir build --output-on-failure
bash scripts/demo.sh        # end-to-end demo with real output
bash scripts/doctor.sh      # toolchain + capability check
```

## What is real

- **Frontend**: hand-written lexer + recursive-descent parser
  (flex/bison are absent in the development VM; `compiler/lexer/lexer.l`
  and `compiler/parser/parser.y` specs are included), AST JSON/tree,
  diagnostics with caret, semantic analysis (scopes, shadowing,
  type checking, return-path analysis).
- **Codegen**: LLVM IR emitted textually — LLVM C++ API headers are
  not installed in the VM, labeled honestly — then verified,
  optimized and codegen'd by clang's LLVM pipeline to native x86-64
  ELF at -O0..-O3. Runtime semantics: wrapping overflow,
  div/mod-by-zero trap, `INT64_MIN / -1` wraps, short-circuit
  `&&`/`||`. Differential tests assert identical output and exit
  code across -O0..-O3 (`tests/differential.sh`, part of CTest).
- **Observability**: `compilerx doctor` probes capabilities live;
  `compilerx profile file.cx -O2` emits `compilerx.profile/1` JSON
  from procfs + rusage + strace, backend labeled
  `"procfs+rusage+strace (fallback, NOT eBPF)"`. eBPF is blocked in
  the VM (`bpf()` EPERM, `unprivileged_bpf_disabled=2`, no
  bpffs/libbpf/perf); `observability/ebpf/syscall_count.bpf.c` is
  libbpf CO-RE source only, not compiled/loaded here. See
  `observability/README.md`.
- **Optimization comparison**: `compilerx compare examples/loop.cx
  --runs 5` emits `compilerx.compare/1` JSON (measured compile time,
  binary/asm size, median wall time including startup,
  `semantics_preserved`). See `docs/optimization.md` and measured
  benchmarks in `docs/benchmarks.md` (`scripts/benchmark.py`
  regenerates `benchmarks/results.json`).
- **Studio**: static viewer (`studio/index.html`, no CDN/backend)
  for AST/profile/compare JSON; `scripts/studio-data.sh` generates
  `studio/data/*.json` from the real CLI, then
  `python3 -m http.server -d studio 8000`.

## Not built / not claimed

SvelteKit/Axum/SQLite studio service and the Rust collector (no Rust
toolchain in the VM), eBPF loading, perf counters, custom LLVM
passes, ARM64 verification. Full split in `docs/final-report.md`.
