# CI optimization V3 — first increment

Pin-keyed source cache survives application version changes. Exclude unused upstream Luau targets from the default build; linked dependencies still build normally. Run all existing CTest cases with up to eight workers and retain per-stage timing, both platforms, packaging and checksums. No cached application binaries are trusted. Consolidated test linking and compiled dependency caching are deferred until symbol and toolchain compatibility can be verified.

Configuration experiment: use FetchContent source override only for a clean cached checkout matching the pinned revision. Otherwise remove invalid checkout and resolve normally. Separate configure, build and test timings; retain diagnostics and packaging. Compiler detection remains enabled.
