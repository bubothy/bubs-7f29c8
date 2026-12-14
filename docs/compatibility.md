# 2026 compatibility policy

Use public API documentation and clean-room experiments. Record reference version, test inputs, observed outputs, tolerances and unsupported behavior. Never label a feature compatible merely because it compiles.

Physics reference: https://create.roblox.com/docs/reference/engine/classes/Workspace#Gravity

Default gravity: 196.2 studs/s². Required future tests: free fall, resting contacts, assemblies, constraints, collision groups, query filters, adaptive stepping, network ownership and character motion. Current box simulation is standalone and not a full Roblox solver.

All changes require Windows and Linux CI. Preserve existing regression tests. No leaked code or proprietary binaries.
