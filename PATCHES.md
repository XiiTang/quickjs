# Boundless patches

Base: QuickJS-NG 0.18.0 (d7215b0ad3fc2c562e8317fd9bca058fd4863804).

This fork carries the patches Boundless needs on the `boundless` branch; `master`
mirrors upstream. Boundless pins it through its `XiiTang/rquickjs` fork.

## WASI stack limit

QuickJS-NG 0.18.0 honors the explicit runtime stack setting on WASI.
Boundless sets 768 KiB before creating its Context, within the 1 MiB guest
linker stack. Boundless's guest bootstrap and recursive RangeError
regressions qualify that setting.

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
