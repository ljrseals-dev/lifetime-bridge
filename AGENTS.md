# AGENTS.md — lifetime-bridge

Rules for any coding agent (human or LLM) working in this repository.

## Invariants (never break)

1. **No raw owning pointers cross a public header.**  
   Public API uses `Token`, `Handle`, `Mapping`, or `std::unique_ptr` / `std::shared_ptr` with clear ownership notes.

2. **Every `unsafe`-equivalent operation has a SAFETY comment** that states the exact lifetime invariant.  
   Example: “Caller must hold the Mapping alive until the CPU pointer is no longer used.”

3. **Teardown is ordered.**  
   Drain references → unmap → free. Never free while a Mapping or outstanding work item still exists.

4. **Partial initialization must roll back.**  
   If step N of init fails, destroy steps 1…N-1 in reverse order. Tests cover the failure paths.

5. **Tests are the oracle.**  
   A change is not “fixed” until the relevant unit test (or a new regression test) passes under ASan/UBSan.

## Allowed changes

- Strengthen SAFETY comments.
- Replace a raw pointer with a Token/Handle.
- Add a regression test that previously would have been use-after-free.
- Document transfer of a pattern into game-engine-docs modules.

## Forbidden

- Introducing `new`/`delete` that cross the public ABI without an owning smart pointer.
- Claiming a lifetime bug is fixed without a failing-then-passing test.
- Touching clock/voltage or any hardware unlock logic (this repo has none; keep it that way).
- Loading anything on real hardware; this is userspace research only.

## Verification loop

```text
1. Propose minimal change + SAFETY comment or ownership transfer.
2. Add or update a test that would have caught the dangling case.
3. Build + ctest (Debug + ASan preferred).
4. If green, document the invariant in docs/ or the header.
5. Stop after three failed attempts and report the unresolved case.
```

## Style

- C++20, no exceptions in the core lifetime path (use error codes or `std::expected` where helpful).
- Headers are self-contained; implementation stays in `.cpp`.
- Prefer `[[nodiscard]]` on factory functions that return owning objects.