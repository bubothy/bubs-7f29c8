# RCCSERVICE-2026
Independent fan-made game runtime, not affiliated with Roblox Corporation.
## Status
Phase 4.4c shared coroutine interrupt budgets, v0.4.11-alpha. No game hosting or client compatibility yet.
## Build
Requires CMake 3.25+ and a C++23 compiler.
```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
See [architecture](docs/architecture.md).

## CI verification

Run the same verification Jenkins uses from the repository root on Linux or Windows:

```sh
cmake -P ci/verify.cmake
```

The verifier builds Release, runs CTest, installs and packages the binary, then smoke-tests
the executable from the extracted archive. It writes the JUnit report to `build-ci/ctest.xml`
and successful Windows ZIP or Linux TAR.GZ packages with SHA-256 files to `build-ci/dist/`.
See [Jenkins setup](docs/ci.md) to run verification automatically.

The GitHub Actions workflow also publishes its own packages and retains them for 14 days.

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

Host coroutine prototype: one registry-rooted coroutine per VM, explicit resume without arguments, numeric yield/return results, shared execution budget and cleanup on close. Trusted host use only; not yet connected to the task queue.
