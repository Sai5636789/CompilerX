#!/usr/bin/env bash
# One scripted end-to-end demo with real output: build, compile, run,
# optimization comparison, profile, capability check, studio data.
set -euo pipefail
cd "$(dirname "$0")/.."
CX=./build/compilerx
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "== CompilerX demo =="
date -u +"date_utc: %Y-%m-%dT%H:%M:%SZ"
uname -srm

if [ ! -x "$CX" ]; then
  echo "-- building"
  cmake -S . -B build >/dev/null
  cmake --build build >/dev/null
fi

echo "-- check + compile factorial at -O2, run native ELF"
"$CX" check examples/factorial.cx
"$CX" compile examples/factorial.cx -O2 -o "$TMP/factorial"
file "$TMP/factorial"
"$TMP/factorial"

echo "-- run fibonacci"
"$CX" run examples/fibonacci.cx

echo "-- compare loop.cx at -O0..-O3 (3 runs each, startup included)"
"$CX" compare examples/loop.cx --runs 3 | python3 -c '
import json, sys
d = json.load(sys.stdin)
print("semantics_preserved:", d["semantics_preserved"])
for lv in d["levels"]:
    print(lv["level"], "median_ms=%.3f" % lv["run_median_ms"],
          "binary_bytes=%d" % lv["binary_bytes"], "stdout=" + lv["stdout"].strip())
'

echo "-- profile factorial (fallback backend, labeled in JSON)"
"$CX" profile examples/factorial.cx -O2 | python3 -c '
import json, sys
d = json.load(sys.stdin)
print("backend:", d["backend"])
print("exit_code:", d["run"]["exit_code"], "stdout:", d["run"]["stdout"].strip())
print("max_rss_kb:", d["run"]["max_rss_kb"], "wall_ms: %.3f" % d["run"]["wall_ms"])
print("syscalls:", d["syscalls"]["total_calls"], "via", d["syscalls"]["source"])
'

echo "-- doctor (live capability probe)"
"$CX" doctor

echo "-- studio data"
bash scripts/studio-data.sh examples/loop.cx
echo "demo ok"
