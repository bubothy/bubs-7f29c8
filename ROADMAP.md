# Runtime roadmap
Baseline: v0.5.20-alpha, Phase 5. Historical phase names below summarize repository history; future phases are proposed, not promises of parity.
| Phase | Scope | State |
|---|---|---|
| 0 | Bootstrap, architecture, build | Foundation present |
| 1 | Jobs, runtime, VM, scheduling | Foundation present |
| 2 | DataModel and world lifecycle | Foundation present |
| 3 | Luau bindings and spatial values | Foundation present |
| 4 | Services, events, clock, tasks, players | Experimental foundation |
| 5 | Physics and mechanisms | Active; see MB-001 |
| 6 | Serialization, replication, transport | Planned |
| 7 | Character simulation and gameplay services | Planned |
| 8 | Isolated hosting and authenticated management | Planned |
| 9 | Platform integration, assets, matchmaking | Planned |
| 10 | Compatibility, scale and operational readiness | Planned |
Security, compatibility and performance are continuous work, not deferred until later phases. Phase 5 exit requires MB-001 acceptance and explicit review of remaining limitations. Phase 6 must not expose untrusted workloads before isolation gates pass. Each later phase needs its own batch charter and acceptance criteria before implementation.
