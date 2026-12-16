# Architectural decision records
ADR-001 (accepted by user direction, 2026-12-15): mega-batch development is default. Large scope, small reversible checkpoints, explicit dependency contracts, integration branch and evidence-based release gates. Tradeoff: greater integration complexity; mitigate via staged review and tests.
ADR-002 (existing architecture): independent clean-room C++23 runtime with pinned Luau/Jolt; public documentation and independent measurements only. See docs/architecture.md and docs/compatibility.md.
ADR-003 (proposed): MB-001 targets Phase 5 completion; v0.6.0-alpha conditional on exit gates. Geometry, compound contacts and stepping designs require separate reviewed decisions before implementation.
New records must include date, status, context, alternatives, decision, consequences, verification and superseding ADR if applicable.

- 2026-12-16: Owner approved accelerated mega-batch execution as permanent policy: grouped acceptance tasks, conditional parallel workers, consolidated integration checks, unchanged 21-phase roadmap and mandatory quality gates. No authorization to bypass review or claim unverified progress.
