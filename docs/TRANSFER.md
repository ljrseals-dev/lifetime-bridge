# Transfer map → game-engine-docs

How the primitives in this scaffold map onto the modular C++20 engine foundation.

| Scaffold type | Engine module | Concrete use |
|---------------|---------------|--------------|
| `Token` | engine-core / engine-assets | Opaque resource ID that travels across subsystem boundaries without exposing storage |
| `Handle<T>` | engine-ecs / engine-rhi | Non-owning view of a component or GPU resource; generation/token_id prevents ABA |
| `Mapping` | engine-rhi | CPU map of a buffer/texture; destructor = unmap; forbids use-after-unmap |
| `RefDrain` + `RefGuard` | engine-core (job system) | Drain outstanding jobs / event listeners before subsystem destroy |
| `InitGuard` | every module | Partial construction of a backend or scene; LIFO rollback on failure |
| `Buffer` | engine-rhi / engine-assets | End-to-end ownership demo: token → map → drain → free |

## Recommended first lifts

1. **RHI buffer map**  
   Replace any raw `void* map()` that the caller is expected to `unmap` later with a `Mapping`-style RAII object. Force unmap in the destructor. Add an ASan test that keeps a dangling pointer and proves the unmap happened.

2. **Job-system shutdown**  
   Before destroying the worker pool, call an equivalent of `wait_zero()`. Existing jobs hold a `RefGuard`. This matches the “interrupt/workqueue must not see freed state” rule.

3. **Subsystem init**  
   Any multi-step `init()` that can fail midway should push cleanups onto an `InitGuard` and only `commit()` on full success.

4. **Asset / plugin boundary**  
   Cross-DLL or cross-module resource pointers become `Token` + `Handle`. The owning side keeps the `Token`; the consumer only ever sees a `Handle`.

## Agent workflow

Follow `AGENTS.md`. The verification loop is intentionally identical in spirit to the oracle gates used in bare-metal research kernels: propose → minimal change → test that would have failed → prove green under sanitizers.

## Non-goals

- This scaffold does not implement a real GPU backend, Vulkan, or CUDA.
- It does not load kernel modules or talk to hardware.
- Clock / voltage / unlock paths are intentionally absent.