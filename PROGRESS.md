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
