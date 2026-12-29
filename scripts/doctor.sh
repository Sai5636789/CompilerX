#!/usr/bin/env bash
# Environment/capability check: toolchain presence plus the live eBPF
# probe from `compilerx doctor`. Reports only what it finds.
set -uo pipefail
cd "$(dirname "$0")/.."
for tool in cmake g++ clang python3 strace flex bison rustc cargo perf bpftool bpftrace; do
  if command -v "$tool" >/dev/null 2>&1; then
    echo "$tool: $(command -v "$tool")"
  else
    echo "$tool: absent"
  fi
done
if [ -x ./build/compilerx ]; then
  ./build/compilerx doctor
else
  echo "compilerx: not built (cmake -S . -B build && cmake --build build)"
fi
