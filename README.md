# RCCSERVICE-2026
Independent fan-made game runtime, not affiliated with Roblox Corporation.
## Status
Phase 0.2 experimental Luau runtime, v0.0.4-alpha. No game hosting or client compatibility yet.
## Build
Requires CMake 3.25+ and a C++23 compiler.
```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
See [architecture](docs/architecture.md). GitHub Actions builds Windows and Linux.
