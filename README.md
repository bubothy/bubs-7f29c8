# RCCSERVICE-2026
Independent fan-made game runtime, not affiliated with Roblox Corporation.
## Status
Phase 1.4 experimental sequential scheduler, v0.1.3-alpha. No game hosting or client compatibility yet.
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
