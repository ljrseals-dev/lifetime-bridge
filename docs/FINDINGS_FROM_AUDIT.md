# Findings distilled from the nvdriver-style audit

The original audit request targeted dangling pointers across:

1. FFI boundary (Rust core ↔ C shim)
2. DMA / dma-buf / P2PDMA export
3. Interrupt handlers & workqueues
4. Unload / error rollback
5. Raw pointers, `ManuallyDrop`, `from_raw`

Because a full kernel build + QEMU gate is outside this environment, the audit produced **static** candidates only. The patterns below are the ones that transfer cleanly into userspace C++20 and are implemented in this scaffold.

## Pattern → scaffold mapping

| Audit concern | Status in original | Scaffold answer |
|---------------|--------------------|-----------------|
| Pointer handed across FFI without ownership token | SUSPECTED (needs live run) | `Token` is the only thing that crosses; `Handle` is non-owning and stamped with token id |
| CPU pointer from map used after unmap / free | SUSPECTED | `Mapping` forces unmap in destructor; CPU pointer is invalid after `force_unmap` |
| Work item / IRQ holds pointer to freed GPU state | SUSPECTED | `RefDrain` + `wait_zero()` before free |
| Partial init leaves dangling state on error | SUSPECTED | `InitGuard` LIFO rollback |
| Double-free / use-after-free on unload | SUSPECTED | Explicit `destroy()` path that drains then releases |

## What was *not* claimed fixed

No kernel module was loaded. No `validate_all.sh`, stack-frame gate, or QEMU oracle was executed. Therefore every original finding remains **SUSPECTED** until the owner of the driver tree runs the real checks.

This repository only proves the *userspace analogues* under ASan/UBSan and CTest.

## Minimal fix philosophy (carried forward)

- Prefer ownership transfer over more comments.
- When a raw pointer must exist, a SAFETY comment states the exact invariant.
- Every fix ships with a regression test that would have been use-after-free.
- Stop after three failed verification attempts and report the unresolved case.