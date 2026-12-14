# Phase 0 architecture
Independent clean-room runtime. No proprietary Roblox binaries or official authentication dependencies.
## Boundaries
- Engine: DataModel, Luau scripting, physics, replication and serialization.
- Server: job lifecycle, scheduling, diagnostics and authenticated management.
- Platform: separate authentication, asset storage and matchmaking.
## Planned dependencies
Open-source Luau, Jolt Physics and GameNetworkingSockets; versions and licenses must be reviewed and pinned before integration.
## Security
Default-deny management access; isolate untrusted jobs in separate processes with OS-enforced resource limits. No public script execution endpoint. Validate all network inputs. Never embed credentials.
## Exit criteria
Windows and Linux bootstrap builds and tests pass; dependency and threat-model reviews completed before accepting untrusted workloads.
## Non-goals
This bootstrap does not implement game simulation, Roblox protocol compatibility or hosting.
