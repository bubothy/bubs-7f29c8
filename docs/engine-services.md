# Engine services

Phase 4.1 expands lazy, per-world singleton discovery to RunService, ServerScriptService, StarterGui and StarterPlayer. These are protected registry objects, not functional implementations of the corresponding engine services. They consume normal world capacity. No frame callbacks, script startup or player spawning is implemented yet.
