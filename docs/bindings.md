# Native Luau bridge

Phase 3.1 exposes a temporary read-only worldSize() function to job VMs, returning the current native registry size. Standalone VMs do not expose it. The job owns the world and destroys the VM before the world, including implicit destruction. RuntimeSession callers supplying a world must preserve its lifetime until VM closure. This is a trusted-source experimental bridge, not a security boundary or a Roblox API. Instance userdata and mutation are deferred.

## Phase 3.2
Experimental worldRoot(), instanceChild(handle, name), and instanceAlive(handle) expose read-only full userdata. Handles store a world pointer and monotonic ID, not a record pointer. Destroyed handles cannot traverse children; missing children return nil. Metatables are protected and read-only. No identity equality, property access or mutation yet. The world must outlive its VM. Trusted scripts only.
