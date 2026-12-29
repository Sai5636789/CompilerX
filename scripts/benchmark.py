#!/usr/bin/env python3
"""Measured benchmarks only.

Runs `compilerx compare` (same emitted LLVM IR compiled by clang at
-O0/-O1/-O2/-O3, each native binary run N times) for the example
programs and writes benchmarks/results.json plus a printed table.

Wall time includes process startup. No perf counters are used (perf is
unavailable in the development VM) and no number is estimated: every
value below comes from a run of this script on the recorded machine.
Re-run it to refresh; do not hand-edit results.json.
"""
import datetime
import json
import os
import platform
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CX = os.environ.get("CX", os.path.join(ROOT, "build", "compilerx"))
RUNS = int(sys.argv[1]) if len(sys.argv) > 1 else 10
PROGRAMS = ["examples/factorial.cx", "examples/fibonacci.cx", "examples/loop.cx"]


def first_line(cmd):
    try:
        return subprocess.run(cmd, capture_output=True, text=True, timeout=10).stdout.splitlines()[0]
    except Exception:
        return "unknown"


def main():
    results = []
    for prog in PROGRAMS:
        out = subprocess.run(
            [CX, "compare", prog, "--runs", str(RUNS)],
            cwd=ROOT, capture_output=True, text=True, timeout=300,
        )
        if out.returncode != 0:
            print(f"benchmark failed for {prog}: {out.stderr}", file=sys.stderr)
            return 1
        results.append(json.loads(out.stdout))

    report = {
        "schema": "compilerx.benchmarks/1",
        "generated_at_utc": datetime.datetime.now(datetime.timezone.utc).isoformat(),
        "machine": {
            "system": platform.system(),
            "release": platform.release(),
            "machine": platform.machine(),
            "python": platform.python_version(),
            "clang": first_line(["clang", "--version"]),
        },
        "runs_per_level": RUNS,
        "method": (
            "compilerx compare: same emitted LLVM IR compiled by clang at "
            "-O0/-O1/-O2/-O3; compile_ms is one measured clang invocation, "
            "run_median_ms/run_min_ms are wall time over the runs and "
            "include process startup. Short programs are startup-dominated; "
            "only loop.cx is long enough for level deltas to mean much. "
            "No perf counters; single machine, single session."
        ),
        "results": results,
    }
    os.makedirs(os.path.join(ROOT, "benchmarks"), exist_ok=True)
    path = os.path.join(ROOT, "benchmarks", "results.json")
    with open(path, "w") as f:
        json.dump(report, f, indent=2)
        f.write("\n")

    print(f"runs per level: {RUNS}  (wall time includes process startup)")
    for r in results:
        print(f"\n{r['source']}  semantics_preserved={r['semantics_preserved']}")
        print(f"{'level':<6} {'compile_ms':>11} {'binary_B':>9} {'asm_B':>7} {'median_ms':>10} {'min_ms':>8}  stdout")
        for lv in r["levels"]:
            print(
                f"{lv['level']:<6} {lv['compile_ms']:>11.2f} {lv['binary_bytes']:>9} "
                f"{lv['asm_bytes']:>7} {lv['run_median_ms']:>10.3f} {lv['run_min_ms']:>8.3f}  "
                f"{lv['stdout'].strip()}"
            )
    print(f"\nwrote {os.path.relpath(path, ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
