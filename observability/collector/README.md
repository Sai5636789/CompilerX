# Collector
Rust/Tokio/Axum collector: not built yet — rustc/cargo absent in this VM
(checked 2026-12-27). Current collector is C++
(`compiler/observability/observe.cpp`) exposed as `compilerx profile|doctor`,
emitting `compilerx.profile/1` JSON (see ../README.md). The schema is the
contract for the future Rust port; no Rust code is claimed here.
