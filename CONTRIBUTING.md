# Contributing

Start from the current main branch unless your change depends on an open PR. If it does, branch from that PR and record the dependency and base commit. Give each lane one owner and one testable outcome. Agree on shared interfaces before dependent work starts. Keep benchmark experiments separate from runtime changes.

## Fast local checks

Reuse the same build directory. Configure once, build only the test target you need, then run its matching CTest case. For example, from the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target rcc_inertia_tests --parallel 2
ctest --test-dir build -C Release --output-on-failure --no-tests=error -R "^luau_inertia$"
```

| Work area | Build target | CTest name |
| --- | --- | --- |
| Inertia | `rcc_inertia_tests` | `luau_inertia` |
| Collision queries | `rcc_query_tests` | `luau_physics_queries` |
| World physics | `rcc_world_physics_tests` | `world_physics` |
| Movers | `rcc_mover_tests` | `luau_mover` |
| Contacts | `rcc_contact_tests` | `luau_contact` |

## Check the combined result

Integrate dependent changes in order. Before merging, record the tested combined revision, full Windows and Linux CI runs, and independent review. Focused checks and older per-branch runs do not replace that gate. Report unavailable checks as pending.

Use [the compatibility policy](docs/compatibility.md) for reference measurements and compatibility claims.
