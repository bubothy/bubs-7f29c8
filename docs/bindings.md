# Native Luau bridge

Phase 3.1 exposes a temporary read-only worldSize() function to job VMs, returning the current native registry size. Standalone VMs do not expose it. The job owns the world and destroys the VM before the world, including implicit destruction. RuntimeSession callers supplying a world must preserve its lifetime until VM closure. This is a trusted-source experimental bridge, not a security boundary or a Roblox API. Instance userdata and mutation are deferred.
