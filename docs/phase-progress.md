# Phase progress preview

Owner-supplied original roadmap restored 2026-12-15. Main audited baseline v0.5.20-alpha at bcf097503623e561c3563afc884621c2f8aed26d. Previous 11-phase maturity estimate is withdrawn.

| Phase | Development objective | Status |
|---|---|---|
| 0 | Architecture and foundations | Complete |
| 1 | RCCService runtime | Complete |
| 2 | DataModel | Complete |
| 3 | Luau integration | Complete |
| 4 | Engine services | Complete |
| 5 | Physics engine | In progress |
| 6 | Networking and replication | Planned |
| 7 | Place loading and serialization | Planned |
| 8 | Characters and animation | Planned |
| 9 | Custom native game client | Planned |
| 10 | Modern rendering engine | Planned |
| 11 | Authentication and join tickets | Planned |
| 12 | Matchmaking and orchestration | Planned |
| 13 | Persistent data and storage | Planned |
| 14 | Custom Studio | Planned |
| 15 | Browser game client | Planned |
| 16 | Mobile game client | Planned |
| 17 | Security and moderation | Planned |
| 18 | Performance and compatibility | Planned |
| 19 | Public alpha | Planned |
| 20 | Beta | Planned |

Five of 21 milestones are marked complete (23.8% by count); one active (4.8%); 15 planned (71.4%). Excluding Phase 0, four of 20 development phases are complete (20%). These are milestone counts, not effort-weighted progress or compatibility. No independent phase exit certification inferred.

## Active phase
MB-001 covers collision group lifecycle, physical properties, assemblies, geometry, queries, stepping, performance, reference tests, QA and documentation. See BATCHES.md and docs/physics.md. No implementation started in governance checkpoint. Before implementation: independent review and exact-head CI for PR #77, merge governance, inventory concurrent branches, establish baseline and interface contracts. Candidate v0.6.0-alpha conditional on exit gates.

## Proposed phase exit deliverables (planning, not verified completion)

| Phase | Exit deliverables |
|---|---|
| 6 | Transport, replication lifecycle, authority, interest management, malformed packet tests |
| 7 | Versioned place format, instance/reference round trips, bounded parsing, asset resolution |
| 8 | Character controllers, rigs, animation blending, locomotion and replication integration |
| 9 | Native client connection, input, camera, scene synchronization, playable vertical slice |
| 10 | Rendering pipeline, materials, lighting, shadows, resource lifetime and GPU benchmarks |
| 11 | Independent identity, expiring signed join tickets, replay prevention and key rotation |
| 12 | Server allocation, queues, health checks, lifecycle and failure recovery |
| 13 | Durable storage, concurrency, quotas, backups and recovery tests |
| 14 | Studio scene editing, properties, scripting, undo, playtest and save/publish |
| 15 | Browser runtime, rendering, input, transport and browser compatibility |
| 16 | Mobile runtime, touch, lifecycle, thermal and memory budgets |
| 17 | Isolation, abuse controls, moderation, security review and incident response |
| 18 | Profiling, scale tests, reference compatibility matrix and regression budgets |
| 19 | Controlled public alpha, monitoring, support, rollback and feedback |
| 20 | Beta reliability, defect closure, operational readiness and release criteria |

These are proposed exit deliverables, not approved exhaustive specifications. No phase is consolidated. Security and performance remain continuous. Progress is milestone-count based until acceptance criteria and effort weights are baselined.
