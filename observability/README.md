# Observability (Day 3)

## Honest status in this VM (x86_64, checked 2026-12-27)
- **eBPF: blocked.** `bpf(BPF_MAP_CREATE)` probe → `EPERM`;
  `unprivileged_bpf_disabled=2`, no bpffs (`/sys/fs/bpf` absent), no libbpf
  headers, no `bpftool`/`bpftrace`/`perf`. BTF (`/sys/kernel/btf/vmlinux`) exists.
  `compilerx doctor` re-probes and reports this live; nothing here claims
  eBPF telemetry was collected.
- **Fallback backend (labeled, real data):** `procfs + rusage + strace`.
  `compilerx profile file.cx -O2` compiles the program, runs it capturing
  stdout/exit/wall+user+sys time, `wait4` rusage (max RSS, page faults,
  context switches), samples `/proc/<pid>/status` VmRSS while it runs, then
  re-runs under `strace -f -c` and parses real per-syscall counts/errors.
  Output is one JSON object, schema `compilerx.profile/1`, with
  `"backend": "procfs+rusage+strace (fallback, NOT eBPF)"`.
- **perf:** absent in this VM, so no perf counters are reported (not faked).

## eBPF source
`ebpf/syscall_count.bpf.c` — libbpf CO-RE tracepoint
(`raw_syscalls/sys_enter`) counting syscalls per (pid, syscall_nr) in a hash
map, with a loader-set `target_pid` filter. Source only here; build/load
instructions in the file header for a privileged host with libbpf. When eBPF
becomes usable, its counts feed the same `syscalls.by_name` schema below.

## Collector
`collector/` — the Rust/Tokio collector from the plan is **not** built:
rustc/cargo are absent in this VM. The collector role is currently the C++
module `compiler/observability/observe.cpp` behind `compilerx profile|doctor`,
emitting the shared schema. Porting it to Rust is a Day 4/5 item if a Rust
toolchain is available; the JSON schema stays the contract either way.

## Event / profile schema (`compilerx.profile/1`)
```json
{
  "schema": "compilerx.profile/1",
  "source": "examples/factorial.cx",
  "backend": "procfs+rusage+strace (fallback, NOT eBPF)",
  "capabilities": { "kernel": "...", "arch": "x86_64", "ebpf_usable": false,
    "ebpf_blocker": "bpf(BPF_MAP_CREATE) failed: Operation not permitted",
    "btf_vmlinux": true, "bpffs_mounted": false,
    "unprivileged_bpf_disabled": "2", "perf_event_paranoid": "4",
    "tools": {"strace": true, "perf": false, "bpftool": false,
              "bpftrace": false, "libbpf_headers": false} },
  "run": { "exit_code": 0, "stdout": "3628800\n", "wall_ms": 0.0,
    "user_ms": 0.0, "sys_ms": 0.0, "max_rss_kb": 0, "minor_faults": 0,
    "major_faults": 0, "voluntary_ctx_switches": 0,
    "involuntary_ctx_switches": 0, "procfs_sampled_peak_rss_kb": 0,
    "procfs_samples": 0 },
  "syscalls": { "source": "strace -f -c", "total_calls": 0,
    "by_name": [{"name": "write", "calls": 1, "errors": 0, "seconds": 0.0}] }
}
```
Notes: very short programs may finish before a procfs sample lands
(`procfs_samples: 0`); `max_rss_kb` from rusage is always real.
