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

## Report a configured heap denial to the embedder

Upstream's calloc, malloc and realloc checks return null when QuickJS refuses
the configured limit. JavaScript may catch the exception, and engine paths such
as Promise reaction enqueue can discard the failure. Backing allocator failure
also returns null. Boundless needs the configured denial itself so its WASI
host can trap and record the instance's cause before guest execution resumes.
The optional per-runtime hook runs only at those three configured comparisons.
Runtimes without a hook retain upstream behavior.

Regression: the API test exercises calloc, malloc and realloc denials, invalid
requests and a disabled hook. Boundless also exercises a guest that tries to
catch the denial and checks the Command's typed result.

## Read an active call location without constructing an Error

Boundless's program-guest uses JS_GetActiveLocation through rquickjs to
identify the nearest active module frame within a fixed depth. The ordinary
Error path observes application hooks and has a first-line fallback. Preserve
that path unchanged for JavaScript. For the embedder, require an actual
decoded mapping and a valid saved next PC. Never guess an outer call site.
The walk neither allocates nor calls JavaScript. It copies out integers only.

Run tests/active-location.c instead of quickjs.c with the usual engine
sources. It covers native depth, barriers, missing frames, unrelated names,
PC bounds and absent or truncated mappings. On upgrade recheck callback frame
creation, bytecode classes, next-PC saves including tail calls and resumption,
table encoding, barriers and debug/optimization flags against the guest tests.
Reassess when upstream offers an equivalent hook-independent query.

A saved PC must belong to the current operation. Upstream 0.16.2 and
0.19.0 can leave a prior call in cur_pc when field definition invokes a
Proxy trap. A second field then appears to be the first. Mark the location
unknown around implicit callbacks without a reliable save (including
class heritage, key conversion, global reference lookup, suppressed error
construction and iterator cleanup). Keep cur_pc intact for Error and
resumption. Check these paths on each upgrade. tests/active-location.c
also rejects stale PCs and a first mapping beyond the query. Boundless's
call_site tests cover both field forms and a nearer module trap.
