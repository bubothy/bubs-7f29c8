# Phase 2.1 native object foundation
Independent clean-room C++ object registry. Each DataModel owns its root and bounded records. IDs are monotonic and local to a model, not cross-world handles. Capacity includes root (minimum one). Creation requires an existing parent, a supported kind and a nonempty name of at most 128 bytes without NUL. Returned records are copies. Creation-only hierarchy prevents cycles by construction. Names need not be unique. No mutation, destruction, service registry, properties, Luau bindings, physics, serialization or per-job integration yet.
## Planned milestones
2.2 hierarchy traversal and reparenting; 2.3 destruction and lifetime; 2.4 typed properties; 2.5 service registry; 2.6 per-job ownership; 2.7 integration gate.

## Phase 2.2
Native children, descendants, findFirstChild, isDescendantOf and setParent operations. Queries return IDs in ascending creation-ID order, not depth-first order. Duplicate names resolve to the lowest matching child ID. Reparenting rejects missing IDs, root moves, self-parenting and cycles; same-parent moves are successful no-ops. No detached instances. Queries scan the bounded registry and ancestry walks are iterative; no indexed acceleration or Luau bindings yet.

## Phase 2.3
Destroy removes a non-root instance and its current descendants. The complete descendant ID list is collected before mutation, so ancestry remains intact during discovery. Missing IDs and root destruction are rejected. Removed IDs are never reused within the model; capacity is reclaimed. Previously returned record copies are snapshots, not live handles. No callbacks, detached objects, concurrent access or Luau bindings yet.

## Phase 2.4
Native fixed-schema properties use a variant of string, bool, double, Vector3 and Color3. Name is readable on all instances and writable except root. Part-only defaults: position (0,0,0), size (4,1,2), color (0.64,0.64,0.64), anchored false, collision true, transparency and reflectance zero. Reject wrong types, unknown properties, nonfinite components, nonpositive sizes and color/opacity values outside [0,1]. These are independent engine defaults, not verified Roblox compatibility. Properties are stored metadata only; no physics, rendering, events or script binding yet.

## Phase 2.5
The native getService API lazily creates one protected root child per supported service name: Workspace, Players, Lighting, ReplicatedStorage and ServerStorage. Services consume normal instance capacity, cannot be created via create, renamed, reparented or destroyed. Ordinary instances with matching names do not impersonate services. Registry lookup is per DataModel. Services are structural placeholders only; no player management, lighting, replication or storage behavior or access enforcement yet.

## Phase 2.6
Each running job owns a separate native DataModel alongside its VM. JobManager accepts an optional world capacity (default 1024 instances, including root). World IDs are local to each model, not globally unique. The native world(id) accessor returns a borrowed pointer valid only while the job remains running; callers must not retain it across finish, execution failure, shutdown or manager destruction. Worlds are released on those transitions. This is single-threaded logical separation, not OS security isolation. Luau cannot access the world yet.

## Phase 2.7
The phase2_integration regression test exercises 32 repeated two-job lifecycles (64 worlds), service identity and protection, typed properties and invalid values, hierarchy changes, subtree deletion, world separation, successful and failing trusted scripts, cleanup and shutdown. Native world operations and Luau execution remain separate; this test does not establish script bindings, physics, networking or security isolation.
