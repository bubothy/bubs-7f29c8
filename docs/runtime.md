# Phase 0.2 runtime
Luau is pinned to upstream release 0.680 commit e190754565fd9aae95d81007902fe184193b0689. This initial integration exercises trusted, embedded smoke-test scripts only. VM sandboxing and interrupt callbacks are defense-in-depth, not a production isolation boundary. Memory quotas, compiler input limits, OS process isolation, wall-clock watchdogs and dependency review remain mandatory before accepting untrusted code. CI must pass on both platforms before merging.

## VM allocation quota
The smoke-test VM uses a 4 MiB allocator cap. Allocation growth beyond the cap is rejected, and a test checks LUA_ERRMEM. This does not cap compiler allocations, host memory or OS resources. Only embedded trusted tests are supported.

## Diagnostics
Smoke tests emit key=value records with epoch milliseconds, test severity, outcome category, VM allocation usage and peak, and remaining interrupt callbacks. Expected failures must match their specific category. These are test diagnostics, not production logging or a security boundary.

## Runtime configuration
`rccservice --check-config --memory-mib 8 --interrupt-budget 200` validates settings and runs a trusted arithmetic probe with those limits. Defaults: 4 MiB and 100 interrupt callbacks. Accepted ranges: 2–64 MiB and 10–10000 callbacks. Unknown, duplicate, missing and malformed options are rejected. This is not a wall-clock limit or a production server configuration interface.

## Integration gate
CI exercises configuration bounds and malformed inputs, checks that VM allocations return to zero after close, and extracts each archive to execute its packaged binary before upload. Passing these checks establishes the experimental Phase 0.2 baseline only; untrusted code and multiplayer hosting remain unsupported.

## Phase 1.2 interface
The static rcc_runtime library exposes executeTrusted with validated per-call configuration and structured results. Each invocation creates and closes its own VM; numeric results are optional. The CLI retains its existing test diagnostics. Tests cover independent globals, nonnumeric returns, interrupt limits and invalid configuration. This is synchronous and trusted-only, not persistent per-job VM ownership or OS isolation.
