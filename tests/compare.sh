#!/usr/bin/env bash
set -euo pipefail
CX="$1"; cd "$(dirname "$0")/.."
out=$("$CX" compare examples/loop.cx --runs 3)
echo "$out"
grep -q '"semantics_preserved":true' <<<"$out"
grep -q '"level":"-O3"' <<<"$out"
# studio is static, no CDN / external assets
test -f studio/index.html
! grep -Eq 'https?://|cdn' studio/index.html
grep -q 'compilerx.compare/1' studio/index.html
grep -q 'compilerx.profile/1' studio/index.html
echo "compare+studio e2e ok"
