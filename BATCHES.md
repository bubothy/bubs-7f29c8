# Mega-batch development
MB-001: Phase 5 physics completion candidate. Status in progress. Candidate release v0.6.0-alpha only if Phase 5 exit gates pass; otherwise retain 0.5.x.
| Workstream | Deliverable | Acceptance |
|---|---|---|
| A | Collision group lifecycle | Rename/remove, assignment and filter invariants |
| B | Physical properties | Density/friction/elasticity/massless validation and tests |
| C | Assemblies | Root selection, compound contacts, momentum and lifecycle |
| D | Geometry | Sphere/cylinder/capsule/convex support with shape-specific tests |
| E | Queries | Spatial indexing, filters, edge cases and equivalence fixtures |
| F | Simulation | Stepping policy, stability, deterministic regression |
| G | Performance | Contact scaling, memory and repeatable benchmark comparisons |
| H | Compatibility | Independent reference fixtures and documented mismatches |
| I | QA | Cross-platform CI, sanitizer/stress and integration review |
| J | Documentation | API limits, progress, decisions and handoff |
Terrain/water requires explicit scope decision before Phase 5 exit; do not silently mark it complete.
Sequence: baseline and contracts; A/B/D in parallel only after shared interfaces agreed; C depends on B/D; E depends on D and filter contracts; F depends on C; G measures throughout; H/I/J continuous. Assign one owner per shared interface. Integrate in dependency order with reversible commits, run gates at each checkpoint, then one release PR. Split workstreams further if risk or conflicts demand it; large batch does not mean giant unreviewable commit.

## MB-001 mandatory Phase 5 exit policy (owner authorized 2026-12-15)
Approximately 90% maturity is a planning target only; no percentage substitutes for evidence. All mandatory acceptance tests must pass; zero unresolved critical/high defects; supported memory-safety configurations verified; architecture ready for Phase 6 replication; remaining optional limitations documented; required independent reference cases verified.

| Area | Required acceptance evidence |
|---|---|
| Rigid bodies | Free fall, resting contact, impulse and momentum fixtures; finite state under stress |
| Collision groups | Registration, rename/removal, assignment, symmetric filtering and lifecycle regressions |
| Queries | Ray/shape casts and overlap filtering, boundary cases and bounded workloads |
| Assemblies | Root selection, mass/inertia, compound contacts, weld lifecycle and momentum tests |
| Constraints/movers | Required hinge, spring, alignment and velocity behavior; limits and reaction tests |
| Contacts/sleep | Contact begin/end, sensor semantics, wake/support changes and lifecycle tests |
| Physical properties | Density, friction, elasticity and massless semantics with validation |
| Geometry | Required box, sphere, cylinder, capsule and convex fixtures; terrain/water scope explicitly resolved |
| Stepping | Stable baseline stepping, bounded catch-up, repeatable regression fixtures |
| Performance | Baseline benchmarks, declared budgets and no unexplained regressions |
| Reference compatibility | Independent observations with version, fixture, tolerance and result recorded |
| Networking readiness | Stable identities, serializable physics state, authority boundary and snapshot contract reviewed |

Deferred candidates: advanced adaptive stepping, extreme-scale optimization, rare constraint cases, specialized geometry, exhaustive compatibility and hardware-specific tuning. Defer only after required behavior passes and dependency impact is reviewed; record owner, rationale, follow-up phase and regression coverage. No deferral of safety or correctness defects. Before coding, inventory source/tests and concurrent branches, establish baseline and numeric tolerances. Follow QUALITY_GATES.md; no merge or release without exact-head CI and independent review.

## Accelerated execution policy
Owner approved 2026-12-16. Batch 10–25 related tasks where feasible; retain atomic commits and mandatory gates. Parallel lanes: geometry/query contracts, materials/assemblies, simulation/performance, safety/QA, independent reference evidence, replication readiness. Shared interfaces have one owner; dependent tasks integrate in order. Target 4–6 workers only where actually available. Run targeted checks during development and full exact-head CI at integration; no skipped tests or relaxed tolerances. Resolve regressions within the batch. Record completed, pending and blocked tasks with evidence. No phase consolidation or automatic phase advancement.
