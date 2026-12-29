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

## Day 3 (2026-12-27) — done locally, not pushed
Capability check (live probe in `compilerx doctor`): kernel 7.0.0-58-generic x86_64, BTF present, but eBPF blocked — bpf(BPF_MAP_CREATE)=EPERM, unprivileged_bpf_disabled=2, no bpffs, no libbpf headers/bpftool/bpftrace/perf, rustc/cargo absent. strace present and working.
Implemented: compiler/observability/observe.cpp collector — capability probe JSON, procfs VmRSS sampling + wait4 rusage (wall/user/sys, max RSS, faults, ctx switches), strace -f -c summary parser for real syscall counts; CLI `doctor` and `profile file.cx [-O..] [--no-strace]` emitting compilerx.profile/1 JSON with backend labeled "procfs+rusage+strace (fallback, NOT eBPF)".
eBPF: observability/ebpf/syscall_count.bpf.c libbpf CO-RE tracepoint source (per-pid syscall hash map, target_pid filter) — source only, NOT compiled/loaded here, build instructions in header. Rust collector not built (no toolchain); schema is the contract, see observability/README.md + collector/README.md.
Verified: CTest 5/5 (frontend, semantic_codegen, e2e, observability, profile_e2e). factorial profile: exit 0, stdout 3628800, max_rss 1484 kB, 34 syscalls via strace (mmap 8, write 1, execve 1, access 1 error), procfs samples landed. --no-strace path verified on fibonacci (610).
Next Day 4: optimization comparison O0-O3 + studio/API per plan; eBPF/Rust only if environment gains privileges/toolchain.

## Day 4 (2026-12-28) — done locally, not pushed
Optimization comparison: compiler/optimize/compare.cpp + CLI `compare file.cx [--runs N]` (default 5, max 50). Same emitted LLVM IR compiled by clang at -O0/-O1/-O2/-O3, each native binary run N times; compilerx.compare/1 JSON with measured compile_ms, binary/asm bytes, run median/min ms, exit/stdout, semantics_preserved. Methodology limits in JSON + docs/optimization.md (startup included; perf unavailable in VM, no counters claimed; no custom LLVM pass).
Studio basic: studio/index.html static viewer (no CDN/backend/in-browser compile) rendering compare/profile/AST JSON as tables/bars/tree; scripts/studio-data.sh generates studio/data/{ast,compare,profile}.json from the real CLI; sample data for examples/loop.cx generated. SvelteKit/Axum/SQLite not built (no Rust toolchain) — labeled in studio/README.md.
Example: examples/loop.cx (2M-iteration loop, prints 95998893).
Verified: CTest 7/7 (frontend, semantic_codegen, e2e, observability, profile_e2e, optimization_compare, compare_studio_e2e). compare loop --runs 5: semantics_preserved=true, stdout 95998893 at all levels, median run ms O0 8.92 / O1 4.29 / O2 5.01 / O3 4.26 (single local measurement, startup included), binary 16096B O0 vs 16000B O1-O3. Studio data JSON validated, studio JS node --check ok. Day 1-3 behavior preserved (factorial 3628800).
Next Day 5: correctness/differential tests, benchmarks, docs, demos, final report.

## Correctness, benchmarks, final report (2026-12-29) — done locally
Differential tests: tests/differential.sh in CTest — factorial/fibonacci/loop, edge cases (INT64_MIN/-1 wrap, INT64_MIN%-1=0, wrapping overflow, short-circuit avoiding div/mod traps, recursion depth 50000 sum=1250025000, shadowing, exit code 7), div0/mod0 traps, while/if/else; identical stdout+stderr/exit at -O0..-O3 and equal to spec expected; type-error/undefined rejected.
Benchmarks: scripts/benchmark.py (measured only, startup included, labeled) -> benchmarks/results.json + docs/benchmarks.md. loop.cx 10 runs/level: median ms O0 8.962 / O1 4.315 / O2 4.603 / O3 4.395, binary 16096B O0 vs 16000B O1-O3, semantics_preserved=true all programs; factorial/fibonacci ~1ms startup-dominated, no speedup claimed.
Demo/docs: scripts/demo.sh end-to-end (captured docs/demo-output.txt), scripts/doctor.sh, README final pass, docs/final-report.md honest implemented/partial/blocked split (eBPF load, Rust collector, SvelteKit, perf, ARM64 not claimed).
Verified: CTest 8/8 (added differential).
