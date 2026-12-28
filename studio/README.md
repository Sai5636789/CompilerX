# CompilerX Studio (basic)

Static viewer only — no backend, no CDN, no in-browser compilation.
SvelteKit/Axum/SQLite from the original plan are **not** built: no Rust
toolchain in this VM, and a single static page honestly covers the basic
need (view AST / profile / optimization comparison) without fake services.

```bash
cmake -S . -B build && cmake --build build
scripts/studio-data.sh examples/loop.cx
python3 -m http.server -d studio 8000   # open localhost:8000
```

Or open `studio/index.html` and paste JSON from
`compilerx compare|profile|ast --json`.
