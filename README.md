# CompilerX
CX language compiler + Linux observability (5-day build).

```bash
cmake -S . -B build && cmake --build build
./build/compilerx check examples/factorial.cx
./build/compilerx ir examples/factorial.cx
./build/compilerx compile examples/factorial.cx -O2 -o factorial && ./factorial  # 3628800
./build/compilerx run examples/fibonacci.cx  # 610
ctest --test-dir build
```
Day 1 frontend (hand-written lexer/parser — flex/bison absent in VM; specs included).
Day 2 semantic analysis + LLVM IR -> native ELF via clang/LLVM 23. Honest label: LLVM C++ API headers not installed, so IR is emitted textually and verified/optimized/codegen'd by clang's LLVM pipeline. No eBPF yet — Day 3.
Day 3 observability: `compilerx doctor` (live capability probe) and `compilerx profile file.cx -O2` (JSON, schema compilerx.profile/1). eBPF is blocked in this VM (bpf() EPERM, unprivileged_bpf_disabled=2, no bpffs/libbpf/perf) — profile backend is labeled procfs+rusage+strace fallback, NOT eBPF. eBPF libbpf source in observability/ebpf/ (not compiled/loaded here). See observability/README.md.
Day 4 optimization + studio: `compilerx compare examples/loop.cx --runs 5` compiles the same IR at -O0..-O3, runs each binary, and emits compilerx.compare/1 JSON (compile time, binary/asm size, median wall time, semantics_preserved). See docs/optimization.md. Basic studio is a static viewer (studio/index.html, no CDN/backend): `scripts/studio-data.sh examples/loop.cx` then `python3 -m http.server -d studio`. SvelteKit/Axum/SQLite and perf counters are not built/available here — labeled, not faked.
