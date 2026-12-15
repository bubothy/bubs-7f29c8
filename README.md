# RCCSERVICE-2026
Independent fan-made game runtime, not affiliated with Roblox Corporation.
## Status
Phase 5, v0.5.19-alpha. See [physics capabilities and limitations](docs/physics.md). No game hosting or client compatibility yet.
## Build
Requires CMake 3.25+ and a C++23 compiler.
```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
See [architecture](docs/architecture.md). GitHub Actions builds Windows and Linux.

## CI binaries
Successful GitHub Actions builds upload Windows ZIP and Linux TAR.GZ packages with SHA-256 checksum files. Artifacts are retained for 14 days. Extract the package and run the executable in stage/bin with --version or --self-test. These are experimental smoke-test executables, not game servers.

Run `rccservice --job-demo` for a synchronous trusted arithmetic job. See [job lifecycle](docs/jobs.md).

Run `rccservice --scheduler-demo` to dispatch three trusted tasks across two jobs.

Run `rccservice --status-demo` for local structured status snapshots before and after a trusted task.

Run `rccservice --datamodel-demo` for a native object hierarchy example. See [DataModel](docs/datamodel.md).

The experimental EngineEvent exposes Connect only; trusted C++ hosts emit finite numeric payloads via RuntimeSession::emit between executions. Callback errors retire the session. This is not a production isolation boundary or automatic engine event source.

JobManager::emit routes trusted host events to running jobs only. Event delivery counts as an execution in existing diagnostics and callback failures retire the job and its world. No automatic ticking or remote event ingress.

EngineClock accepts explicit host elapsed seconds, delivers 60 Hz delta events to attached running jobs through EngineEvent, and caps catch-up at eight steps per advance, reporting discarded elapsed time. Failed or stopped jobs are removed on dispatch. No background loop or physics yet. The host must keep JobManager alive longer than EngineClock.

RunService.Heartbeat exposes the same read-only connection facade as EngineEvent, retained independently of script global reassignment. It receives host-emitted numeric delta time, including EngineClock fixed steps; it is not yet a full Roblox-compatible RunService or post-physics event.

TaskQueue is a bounded native logical-tick queue with monotonic IDs, deterministic ready ordering, cancellation and shutdown. Zero delay means next tick. EngineClock owns a native queue and returns ready IDs in its advance report, ordered by simulated tick then ID. Dropped catch-up time does not advance tasks. IDs are clock-local, not job-owned; no callbacks or Luau task APIs yet.

CoroutineLifecycle tracks bounded host-local ready, running and suspended IDs, permits one running entry, rejects cancellation during execution, and retires completed IDs without reuse. This is bookkeeping only; VM thread ownership and task dispatch integration remain pending.

VM-wide callback userdata shares the interrupt budget across Luau coroutine threads. A caught budget exhaustion still retires the session at the host execution boundary. This is not a wall-clock watchdog or a production security boundary.

Host coroutine prototype: up to 32 registry-rooted coroutines per VM, explicit resume without arguments, numeric yield/return results, shared execution budget and cleanup on close. Trusted host use only; not yet connected to the task queue.

Host-selected coroutine IDs support interleaved explicit resumes; ID zero preserves the legacy API. Completed IDs may be reused by the trusted host. No automatic dispatch or script-facing task library yet.

Job-managed host coroutine dispatch tracks execution metrics and retires jobs on runtime failure. Admission errors are nonfatal. Automatic scheduling and script-facing task APIs are not implemented yet.

The host clock can schedule a one-shot resume of a suspended coroutine by job and coroutine ID. Due resumes precede Heartbeat. Hosts must not reuse coroutine IDs while a resume is pending; cancellation removes the queued resume, not the coroutine. Script-facing task APIs remain future work.

A private Luau callback registry prototype bounds pending callbacks to 128 per registry, uses monotonic IDs, and supports one-shot retrieval and cancellation. It is exercised in trusted VM tests only; host dispatch and public task APIs are not wired yet.

Experimental task API: spawn/defer both run on the next host event tick; delay uses 60 Hz ticks; wait is restricted to scheduler-owned coroutines; cancel accepts numeric task IDs. Dispatch runs before Heartbeat and shares its interrupt budget. This is not Roblox API parity: wait currently returns one tick duration, and task errors retire the session. Only trusted scripts are supported.

Host-only player lifecycle prototype: up to 64 players per world, unique positive safe-integer user IDs, protected Player instances, GetPlayers/GetPlayerByUserId, read-only UserId, Parent and ClassName reads. Integration exercises 32 two-job cycles. PlayerAdded/PlayerRemoving signals, authentication, characters and network admission remain future work.

Scheduler prototype: at most eight ready callbacks per fixed tick, ordered by due tick then ID. Overdue work remains queued; task.wait reports elapsed simulated time. Invalid cancellation IDs return false. Callback execution still shares the VM interrupt budget and can retire a job. Player lifecycle signals and native coroutine generation safeguards remain pending.

Host clock resumes now capture a coroutine generation and reject missing or replaced suspended threads. Pending resumes still occupy queue capacity until cancellation or dispatch.

Host player lifecycle: JobManager::addPlayer and removePlayer dispatch connect-only PlayerAdded after insertion and PlayerRemoving before deletion. Direct DataModel mutations bypass events. Callback failure retires the job. Events are synchronous and trusted-host only.

### Phase 5 implementation history (earlier limitations superseded by docs/physics.md)
Pinned Jolt Physics 5.3.0 and added a native shape creation/volume smoke test. This is dependency verification only: runtime simulation, body synchronization, collisions and raycasts are not yet connected. Existing trusted-script limitations remain.

Native physics prototype: bounded box bodies, static/dynamic collision layers, 60 Hz gravity simulation, position reads and cleanup. The regression checks falling and resting on an anchored floor. Standalone host-only adapter; one library owner must outlive all worlds. DataModel, script APIs and raycasts are not connected yet. Gravity is provisionally 9.81 units/s².

## Compatibility target
The target is observable 2026 Roblox behavior, not a 2021 revival. Use public documentation and independently reproducible behavior tests; no proprietary source or binaries. Default gravity is 196.2 studs/s². Fixed 60 Hz is provisional, not a claim of adaptive stepping parity. See docs/compatibility.md.

Host-driven Workspace physics bridge synchronizes collidable box parts and supports per-world Gravity. Prototype limitations: noncollidable parts are excluded, edits rebuild bodies and reset velocity, orientation is not synchronized, gravity is bounded to +/-10000, and the bridge is not yet wired to the job clock. A failed step may leave partial synchronization; caller must treat it as a failure.

Noncollidable box parts now remain simulated under gravity, using a dedicated noncontact collision layer. CanTouch and CanQuery are not implemented; changing collision state still rebuilds bodies.

Single-body AssemblyLinearVelocity is now synchronized and retained across body rebuilds. Welded assemblies, anchored surface velocity and angular velocity remain unsupported. Velocity input is bounded to +/-10000 per axis.

Single-body AssemblyAngularVelocity now synchronizes in radians per second and survives body rebuilds. Orientation itself is not yet synchronized; rebuilds still reset rotation. Full welded assemblies remain pending.

Orientation now uses Jolt Euler conversion in degrees, synchronizes dynamic rotation, and preserves orientation on body rebuild. Roblox-specific YXZ ordering and CFrame compatibility require further work.

Host-side raycasting returns the closest synchronized box body, instance ID, hit position and distance. Queries use the last completed physics synchronization; CanQuery, filters, normals and the Luau Workspace:Raycast API are not yet implemented.

Host raycasts now filter deleted bodies and honor CanQuery for noncollidable parts. Collidable parts remain queryable. Geometry still reflects the last physics step; script raycast API and custom filters remain pending.

Host raycast results now include a world-space surface normal obtained from the hit shape under a read lock. The floor-hit regression checks the upward normal. Luau exposure remains pending.

Native collision groups support 32 numeric groups with symmetric pair filtering, configured before bodies are created. Runtime group changes, named DataModel groups and Luau PhysicsService remain pending.

WorldPhysics now supports named collision groups (Default plus up to 31 custom names), host-side part assignment and symmetric pre-body configuration. Reassignment rebuilds the body on the next step. Names and assignments are bridge-local, not yet exposed as DataModel properties or Luau PhysicsService.

WorldPhysics supports changing named collision rules between simulation steps. Existing bodies are removed and rebuilt from synchronized DataModel state on the next step, discarding cached contacts. Queries during this interval see no bodies; this is a provisional implementation, not seamless runtime parity.

Host raycast options support include/exclude instance roots and descendants, a 256-root limit, and RespectCanCollide-style selection. Empty include lists match nothing. Luau RaycastParams exposure is pending.

Native ray options now select a registered collision group (Default by default), honoring the symmetric collision matrix; unknown names return no hit. Script exposure remains pending.

Collision group names and part assignments now live in the DataModel. PhysicsService discovery and CollisionGroup property validation are available; service methods and seamless query synchronization remain pending.
