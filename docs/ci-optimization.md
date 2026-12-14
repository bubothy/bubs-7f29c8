# CI optimization V3 — first increment

Pin-keyed source cache survives application version changes. Exclude unused upstream Luau targets from the default build; linked dependencies still build normally. Run all existing CTest cases with up to eight workers and retain per-stage timing, both platforms, packaging and checksums. No cached application binaries are trusted. Consolidated test linking and compiled dependency caching are deferred until symbol and toolchain compatibility can be verified.

Second increment: experimental shared standard-library precompiled header for test targets, with an opt-out CMake option. All independent executables and test registrations remain intact. Benchmark before retaining; compiler cache interaction may reduce benefit.
