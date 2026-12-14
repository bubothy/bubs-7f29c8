# Native Luau bridge

Phase 3.1 exposes a temporary read-only worldSize() function to job VMs, returning the current native registry size. Standalone VMs do not expose it. The job owns the world and destroys the VM before the world, including implicit destruction. RuntimeSession callers supplying a world must preserve its lifetime until VM closure. This is a trusted-source experimental bridge, not a security boundary or a Roblox API. Instance userdata and mutation are deferred.

## Phase 3.2
Experimental worldRoot(), instanceChild(handle, name), and instanceAlive(handle) expose read-only full userdata. Handles store a world pointer and monotonic ID, not a record pointer. Destroyed handles cannot traverse children; missing children return nil. Metatables are protected and read-only. No identity equality, property access or mutation yet. The world must outlive its VM. Trusted scripts only.

## Phase 3.3
World-backed sessions expose game (root) and workspace (native Workspace singleton, initialized at VM creation if capacity permits). Workspace consumes one registry slot; a root-only world has nil workspace. Standalone sessions expose neither global. Handle equality compares world and ID, including stale identities; it does not imply liveness. Globals are ordinary script bindings, not immutable names. No service methods or property access yet. Trusted scripts only.

## Phase 3.4
Instance.new(className, optionalParent) creates Folder, Model or Part with the class name as its initial name. Omitted or nil parent means the DataModel root, unlike Roblox detached instances. Invalid classes, parents and exhausted capacity raise script errors. Handles are allocated before native mutation. The constructor table is read-only and only present in world-backed sessions. Native registry capacity bounds object count, not total process memory. Trusted scripts only.

## Phase 3.5
Dot notation reads Name, Anchored, CanCollide, Transparency and Reflectance where supported by the native schema. Assignments use strict string, boolean or numeric types and native validation. Protected instances cannot be modified. Unknown properties, stale handles and unsupported vector/color reads raise errors. Parent, methods and vector/color bindings are deferred. Properties remain metadata only; trusted scripts only.

## Phase 3.6
Instance methods: FindFirstChild (direct only), GetChildren, GetDescendants (creation-ID order), IsA (limited class hierarchy), IsDescendantOf, Destroy, and root-only GetService. Lists are snapshots. Destroy invalidates subtree handles and rejects protected objects. Native temporary allocations are not included in VM quota; trusted scripts only. Parent assignment remains deferred.

## Phase 3.7
Immutable double-precision Vector3 and Color3 userdata, constructors, components, vector arithmetic, Magnitude and Unit, exact equality, and Position/Size/Color round trips. Zero normalization, nonfinite values, overflow, division by zero and out-of-range colors are rejected. Scalar multiplication only; no full Roblox compatibility. Trusted scripts only.

## Phase 3.8
Repeated two-job integration tests exercise creation, spatial properties, hierarchy, invalid input, protected services, stale handles, error retirement and shutdown. These are regression checks for trusted workloads, not a sandbox certification. Native allocations, compiler memory, coroutine execution limits, process isolation and wall-clock watchdogs remain security work before accepting untrusted scripts.
