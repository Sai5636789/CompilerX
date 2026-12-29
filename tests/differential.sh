#!/usr/bin/env bash
# Differential correctness: the same CX program compiled at -O0/-O1/-O2/-O3
# must produce identical stdout+stderr and exit code at every level, and
# match the expected output written from the language specification.
set -uo pipefail
CX="$1"
cd "$(dirname "$0")/.."
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
fail=0
cases=0

# check_case <name> <source-file> <expected-output> <expected-exit>
check_case() {
  local name="$1" src="$2" expected="$3" want_rc="$4"
  cases=$((cases + 1))
  local first_out="" first_rc=""
  for lvl in O0 O1 O2 O3; do
    if ! "$CX" compile "$src" "-$lvl" -o "$TMP/$name.$lvl" >"$TMP/compile.log" 2>&1; then
      echo "FAIL $name -$lvl: compile failed"; cat "$TMP/compile.log"; fail=1; return
    fi
    local out rc
    out="$("$TMP/$name.$lvl" 2>&1)"; rc=$?
    if [ "$lvl" = "O0" ]; then first_out="$out"; first_rc="$rc"; fi
    if [ "$out" != "$first_out" ] || [ "$rc" != "$first_rc" ]; then
      echo "FAIL $name -$lvl: differs from -O0 (rc=$rc vs $first_rc)"; fail=1
    fi
    if [ "$out" != "$expected" ] || [ "$rc" != "$want_rc" ]; then
      echo "FAIL $name -$lvl: got rc=$rc output:"; echo "$out"
      echo "expected rc=$want_rc output:"; echo "$expected"; fail=1
    fi
  done
  echo "ok $name (O0-O3 identical, rc=$want_rc)"
}

check_case factorial examples/factorial.cx "3628800" 0
check_case fibonacci examples/fibonacci.cx "610" 0
check_case loop examples/loop.cx "95998893" 0

cat >"$TMP/edge.cx" <<'CX'
fn sum(n: int) -> int { if n <= 0 { return 0; } return n + sum(n - 1); }
fn main() -> int {
  let lo: int = -9223372036854775807 - 1;
  print(lo / -1);
  print(lo % -1);
  print(9223372036854775807 + 1);
  print(false && (1 / 0 == 0));
  print(true || (1 % 0 == 0));
  print(sum(50000));
  let x: int = 1;
  if true { let x: int = 2; print(x); }
  print(x);
  return 7;
}
CX
check_case edge "$TMP/edge.cx" "$(printf -- '-9223372036854775808\n0\n-9223372036854775808\nfalse\ntrue\n1250025000\n2\n1')" 7

cat >"$TMP/div0.cx" <<'CX'
fn main() -> int { print(1 / 0); return 0; }
CX
check_case div0 "$TMP/div0.cx" "runtime error: div by zero" 1

cat >"$TMP/mod0.cx" <<'CX'
fn main() -> int { print(1 % 0); return 0; }
CX
check_case mod0 "$TMP/mod0.cx" "runtime error: div by zero" 1

cat >"$TMP/while_if.cx" <<'CX'
fn classify(n: int) -> int {
  let total: int = 0;
  let i: int = 1;
  while i <= n {
    if i % 3 == 0 { total = total + i; } else { total = total + 1; }
    i = i + 1;
  }
  return total;
}
fn main() -> int { print(classify(10)); print(classify(10) == 25); return 0; }
CX
check_case while_if "$TMP/while_if.cx" "$(printf '25\ntrue')" 0

# Invalid programs must be rejected before codegen.
for bad in type_error undefined; do
  cases=$((cases + 1))
  if [ "$bad" = type_error ]; then
    printf 'fn main() -> int { let x: int = true; return x; }\n' >"$TMP/$bad.cx"
  else
    printf 'fn main() -> int { return missing; }\n' >"$TMP/$bad.cx"
  fi
  if "$CX" check "$TMP/$bad.cx" >"$TMP/$bad.log" 2>&1; then
    echo "FAIL $bad: invalid program accepted"; fail=1
  else
    echo "ok $bad rejected"
  fi
done

echo "differential: $cases cases x 4 opt levels"
exit "$fail"
