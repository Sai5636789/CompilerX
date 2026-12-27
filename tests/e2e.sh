#!/bin/bash
set -e
BIN=$1; DIR=$(dirname $0)/..
[ "$($BIN run $DIR/examples/factorial.cx)" = "3628800" ]
[ "$($BIN run $DIR/examples/fibonacci.cx)" = "610" ]
$BIN compile $DIR/examples/factorial.cx -O2 -o /tmp/cx_fact
[ "$(/tmp/cx_fact)" = "3628800" ]
file /tmp/cx_fact | grep -q ELF
cat > /tmp/cx_div.cx <<'CX'
fn main() -> int { print(1 / 0); return 0; }
CX
if $BIN run /tmp/cx_div.cx > /tmp/cx_div.out 2>&1; then echo "div0 should fail"; exit 1; fi
grep -q "div by zero" /tmp/cx_div.out
cat > /tmp/cx_sc.cx <<'CX'
fn main() -> int { let b: bool = false && (1 / 0 == 0); print(b); print(true || (1 / 0 == 0)); return 0; }
CX
[ "$($BIN run /tmp/cx_sc.cx)" = "$(printf 'false\ntrue')" ]
echo "e2e passed"
