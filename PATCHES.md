# Boundless patches

This fork carries the patches Boundless needs on the `boundless` branch; `master`
mirrors upstream. Boundless pins it through its `XiiTang/rquickjs` fork.

Based on QuickJS-NG v0.19.0. Upstream now handles the WASI stack guard
and allocation accounting. Keep the recursion and heap regressions in
Boundless when updating the engine.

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

## Close an iteration on continue

Carry [quickjs-ng/quickjs#1876](https://github.com/quickjs-ng/quickjs/pull/1876)
(e724513) for Boundless #3635. A Program can send the last item's value
for every callback if continue skips the iteration's normal close. Route
continue through that close before the increment or test. Keep break,
finally and iterator cleanup. Run tests/test_loop.js and the Program
closure regressions. Retire when a release includes that correction.

## Preserve captured block values across a caught throw

[quickjs-ng/quickjs#1875](https://github.com/quickjs-ng/quickjs/issues/1875)
also affects blocks without continue. A same-function handler can bypass
leave_scope. On re-entry detach that block's old captured slots before
creating any new block functions. Keep normal close, exception dispatch,
function entry and outer bindings unchanged. A captured block pays one
additional close per captured slot on entry. Run tests/test_loop.js
and Boundless #3635's suspended and synchronous Program cases. Recheck
both examples on the next release and retire this when both pass.

A catch parameter's scope must start at the exception label. Previously
the jump skipped entry, so after a second throw the next handler reused
a captured parameter. Move the label ahead of scope entry, keeping the
exception on the stack. No change to exception dispatch or finally.
tests/test_loop.js covers normal exits, rethrows and both binding patterns.
Recheck this case separately when retiring the block patch.

## Reinitialize lexical iteration patterns

In v0.19.0 the next-item jump in for-in and for-of bypasses the
initial scope entry. A default in a destructuring head can silently
read the prior item's value instead of throwing ReferenceError. Emit
scope entry before each lexical pattern, including for-await-of.
Keep the RHS scope, simple stores, var, assignment targets and iterator
cleanup. tests/test_loop.js contrasts lexical patterns and var. Retire
when a release passes these cases. See Boundless #3635.

## Protect catch patterns through initialization

Boundless #6676. A default reading its own uninitialized binding now
throws as required. Install the existing finally handler before the
pattern can throw. Save the exception in a temporary local and clear
it immediately after reloading it. A swap breaks the stack verifier. Include
generator return from a suspended initializer in the same protected
region. Simple and absent parameters keep their bytecode. Retire when
upstream passes test_catch_binding_cleanup in tests/test_loop.js.

## Collect discarded Program values before exhaustion

Boundless #3658. The WASI guest traps on a configured heap denial and
can reach its linear memory ceiling even earlier. Upstream
[#1932](https://github.com/quickjs-ng/quickjs/issues/1932) remains open.
Discussion on [#1934](https://github.com/quickjs-ng/quickjs/pull/1934)
stalled after the November review and December follow-up. Its 4096-byte
reserve still allows property and Map growth to exhaust the heap.
Recheck on upstream changes. Retire each part when a release covers it.

- Upstream schedules at 1.5 times the surviving heap even beyond the
  limit. Cap growth at half the remaining room. Require some growth
  from a sampled low to avoid scanning every object near exhaustion.
  Keep collection reachable after a drop (gc_after_full_heap).
  gc_before_memory_limit checks cycles including growing objects and Maps.
- Upstream can refuse a string or ArrayBuffer backing before another
  object triggers collection. Try collection at those two safe points
  before a configured refusal (gc_before_memory_limit). Keep allocator
  failures, the denial hook and the guest's private delivery refusal.
  Do not collect inside a general allocation or retry a failed mutation.
- Upstream ignores adopted storage. The guest moves Rust byte answers
  into fixed, unshared buffers. Count their growth toward collection
  and discount retained bytes from available room, leaving up to 4 MiB
  before halving so a large live index can amortize scans. Keep the
  heap limit independent. Preserve transfer, detach and callback behavior.
  See gc_counts_external_buffers and the Program tests for retained and
  dropped answers. Retire when upstream accounts for both lifetimes.
- Upstream can collect while constructing an allocation exception
  during release. Skip both automatic triggers there, preserving the
  original failure (gc_not_while_out_of_memory). Recheck
  [#2002](https://github.com/quickjs-ng/quickjs/pull/2002) on upgrade.
