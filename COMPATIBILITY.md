# Compatibility evidence matrix
Canonical policy: docs/compatibility.md. Target observable 2026 behavior using public documentation and independent clean-room tests only.
| Area | Current status | Required evidence |
|---|---|---|
| Gravity/box contacts | Internal prototype | Free fall/rest reference traces |
| Assemblies/constraints/movers | Internal prototype | Mass, inertia, limits, reaction traces |
| Queries/collision groups | Partial internal API | Filter, edge, overlap and lifecycle cases |
| CFrame | Internal implementation | Rotation order and singularity cases |
| Tasks/events/players | Experimental | Ordering, timing and lifecycle traces |
| Terrain/characters/network ownership | Not established | Independent fixtures |
| Client/hosting | Not implemented | Separate protocol and security validation |
For each case record API, reference version/date, public source, input, expected observation, actual engine output, tolerance, test path, commit and status. Status vocabulary: unsupported, internal-only, reference-tested, mismatch. Never use 'compatible' without bounded evidence. Default gravity 196.2 studs/s²; 60 Hz is provisional.
