# Boundless patches

This fork carries the patches Boundless needs on the `boundless` branch; `master`
mirrors upstream. Boundless pins it through its `XiiTang/rquickjs` fork.

## Keep the stack guard on WASI

Upstream disables `JS_SetMaxStackSize` when built for `__wasi__`, so a script that
recurses without end runs until it exhausts the WebAssembly shadow stack and
traps the whole instance. Boundless runs QuickJS inside a wasm instance and sets
a maximum stack below the instance's own stack, so deep recursion must throw a
catchable `RangeError` instead. The patch removes the WASI special case from
`update_stack_limit`; `JS_NewRuntime2` still leaves the limit off until the
embedder sets one.

Regression: Boundless's script runtime test that recurses without end and
expects `RangeError: Maximum call stack size exceeded`.

## Report actual allocation denial to the Boundless WASI host

With `CONFIG_BOUNDLESS_TERMINAL_ALLOCATION`, the runtime's calloc, malloc and
realloc report the configured QuickJS heap check or an actual backing allocation
failure through the private non-returning `boundless.allocation_failed` import.
Realloc compares the total after replacing the old block. Zero and invalid
sizes, including overflowing arena layouts or attempted totals, retain the null
path. Normal GC still runs before the allocation calls. The direct nonzero
allocation of `JSRuntime` reports a bootstrap allocation failure with no limit.
The host owns the terminal report and disposes the whole instance.

At the pinned upstream allocator the same failures return null. QuickJS can
turn that into a JavaScript exception or handle it locally without reporting
it at all. Runtime construction can return null before normal allocator
wrappers exist. Neither path supplies a reliable failure cause to the host.
Builds without the Boundless opt-in keep upstream behavior.

Regression coverage belongs to Boundless's Program guest integration. Witness
terminal denial before a JavaScript catch or Promise continuation, the
reallocation prefix, and a bootstrap denial with phase `start` and no maximum.
