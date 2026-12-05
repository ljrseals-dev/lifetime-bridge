# lifetime-bridge

**C++20 ownership & lifetime research scaffold** for agent-driven game-engine work.

This repository extracts the *patterns* that matter from high-stakes systems code (kernel-style FFI boundaries, DMA buffer lifetimes, interrupt/work-queue references, unload/error rollback) and rewrites them as clean, testable C++20 primitives that plug into a modular engine foundation such as [ljrseals-dev/game-engine-docs](https://github.com/ljrseals-dev/game-engine-docs).

It is **not** a GPU driver. It is a research and verification vehicle:

- Explicit ownership tokens instead of raw pointers across module boundaries
- Deterministic teardown ordering (no use-after-free on “unload”)
- Agent-readable contracts (`AGENTS.md`, `llms.txt`) so offline LLMs can continue the work
- Sanitizer + CTest gates that act as cheap “oracles”

## Goals

| Priority | Pattern | Engine mapping |
|----------|---------|----------------|
| 1 | Ownership token + typed handle | Resource handles in RHI / assets |
| 2 | Scoped mapping with forced unmap | Texture/buffer map lifetimes |
| 3 | Reference drain before destroy | Worker job / event system shutdown |
| 4 | Partial-init rollback | Module / subsystem init failure paths |
| 5 | No raw `new`/`delete` across ABI | Plugin / backend boundaries |

## Quick start

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Sanitizer preset (recommended for lifetime research):

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

## Layout

```
include/lifetime/   Public headers (token, handle, mapping, drain)
src/                Implementation
tests/              Deterministic unit + lifetime regression tests
docs/               Design notes and transfer map to game-engine-docs
AGENTS.md           Contract for coding agents
llms.txt            Compact context for offline LLMs
```

## License

MIT — same spirit as the experimental drivers that motivated the research.
Use, modify, and ship freely.

## Status

Scaffold only. Patterns are intentionally minimal so they can be lifted into a real engine without drag.
See `docs/TRANSFER.md` for the concrete mapping into engine-core / engine-rhi / engine-assets.