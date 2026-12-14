# CI optimization V3 — first increment

Pin-keyed source cache survives application version changes. Exclude unused upstream Luau targets from the default build; linked dependencies still build normally. Run all existing CTest cases with up to eight workers and retain per-stage timing, both platforms, packaging and checksums. No cached application binaries are trusted. Consolidated test linking and compiled dependency caching are deferred until symbol and toolchain compatibility can be verified.

V3.2 PCH rejected: Windows 66s vs 40s baseline; Linux 44s vs 48s. V3.3 experiments with exact-input build cache (no partial restore), keyed by toolchain/image, platform and build sources. Configure/build/test still run on cache hits. Cache transfer cost must be benchmarked. No cache reuse across source changes.
