#!/usr/bin/env bash
# Generate studio/data/*.json from a CX program using the real CLI.
set -euo pipefail
cd "$(dirname "$0")/.."
SRC="${1:-examples/loop.cx}"
CX="${CX:-./build/compilerx}"
mkdir -p studio/data
"$CX" ast "$SRC" --json > studio/data/ast.json
"$CX" compare "$SRC" --runs 5 > studio/data/compare.json
"$CX" profile "$SRC" -O2 > studio/data/profile.json
echo "wrote studio/data/{ast,compare,profile}.json for $SRC"
echo "serve: python3 -m http.server -d studio 8000"
