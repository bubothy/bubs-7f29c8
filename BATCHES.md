# Mega-batch development
MB-001: Phase 5 physics completion candidate. Status planned. Candidate release v0.6.0-alpha only if Phase 5 exit gates pass; otherwise retain 0.5.x.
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
