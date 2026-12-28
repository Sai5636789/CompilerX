// CompilerX eBPF syscall counter (libbpf, CO-RE style).
// STATUS: source only -- NOT compiled or loaded in the current VM.
// Verified blocker there (2026-12-27): bpf(BPF_MAP_CREATE) -> EPERM,
// unprivileged_bpf_disabled=2, no bpffs, no libbpf headers/bpftool/perf.
// Build on a host with libbpf + clang BPF target + privileges:
//   clang -O2 -g -target bpf -c syscall_count.bpf.c -o syscall_count.bpf.o
//   # then load/attach via libbpf skeleton or bpftool, filter by target_pid.
#include "vmlinux.h"
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_tracing.h>

char LICENSE[] SEC("license") = "Dual BSD/GPL";

// Set by the loader before attach; 0 = count all processes.
const volatile __u32 target_pid = 0;

struct key { __u32 pid; __u32 syscall_nr; };

struct {
    __uint(type, BPF_MAP_TYPE_HASH);
    __uint(max_entries, 8192);
    __type(key, struct key);
    __type(value, __u64);
} counts SEC(".maps");

SEC("tracepoint/raw_syscalls/sys_enter")
int handle_sys_enter(struct trace_event_raw_sys_enter *ctx)
{
    __u64 pid_tgid = bpf_get_current_pid_tgid();
    __u32 pid = pid_tgid >> 32;
    if (target_pid && pid != target_pid)
        return 0;
    struct key k = { .pid = pid, .syscall_nr = (__u32)ctx->id };
    __u64 *v = bpf_map_lookup_elem(&counts, &k);
    __u64 one = 1;
    if (v)
        __sync_fetch_and_add(v, 1);
    else
        bpf_map_update_elem(&counts, &k, &one, BPF_NOEXIST);
    return 0;
}
