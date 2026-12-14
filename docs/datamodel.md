# Phase 2.1 native object foundation
Independent clean-room C++ object registry. Each DataModel owns its root and bounded records. IDs are monotonic and local to a model, not cross-world handles. Capacity includes root (minimum one). Creation requires an existing parent, a supported kind and a nonempty name of at most 128 bytes without NUL. Returned records are copies. Creation-only hierarchy prevents cycles by construction. Names need not be unique. No mutation, destruction, service registry, properties, Luau bindings, physics, serialization or per-job integration yet.
## Planned milestones
2.2 hierarchy traversal and reparenting; 2.3 destruction and lifetime; 2.4 typed properties; 2.5 service registry; 2.6 per-job ownership; 2.7 integration gate.
