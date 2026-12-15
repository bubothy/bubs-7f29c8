# Phase 5 physics in v0.5.17-alpha

## Script contract

World-backed sessions expose PhysicsService registration, registration checks, group enumeration (name only), pair reads and symmetric pair writes. Default occupies slot zero of 32. Only registered names may be assigned to parts and filters. Unknown pairs read as collidable. Rename and removal are pending. Each DataModel owns the rules. Changing a rule invalidates synchronized Jolt bodies on the next step.

```lua
local physics = game:GetService("PhysicsService")
physics:RegisterCollisionGroup("Sensor")
local params = RaycastParams.new()
params.CollisionGroup = "Sensor"
params.FilterType = Enum.RaycastFilterType.Exclude
params.FilterDescendantsInstances = {}
local hit = workspace:Raycast(Vector3.new(0,20,0), Vector3.new(0,-40,0), params)
if hit then print(hit.Instance.Name, hit.Distance) end
```

Raycast, Spherecast and Blockcast return nil or a read-only table with Instance, Position, Normal and Distance. Direction includes travel length. Initial intersections and zero travel are skipped. GetPartBoundsInBox and GetPartBoundsInRadius use OverlapParams with MaxParts (zero means unlimited). Results follow ascending instance IDs. Both parameter types snapshot up to 256 filter roots, include descendants, and support RespectCanCollide. Enum values are strings. IgnoreWater is stored for future terrain support. CFrame.new supports translation only. Query boxes stay axis-aligned while targets can rotate.

Queries scan current Workspace descendants, including edits before simulation. A separating-axis interval test handles moving boxes. Sphere sweeps solve distance to the nearest box feature over intervals delimited by face planes. Native WorldPhysics raycasts retain Jolt's synchronized poses. Differences at edges, grazing hits and initial contact need additional reference measurements. Linear scans plus ancestry checks suit small trusted test scenes only.

## Simulation ownership

Keep PhysicsLibrary alive across all worlds. Create one WorldPhysics per simulated job and pass a callback to EngineClock::advance(seconds, callback) that selects the matching world by job ID and returns its step() result. Destroy the bridge before retiring its job. The default overload remains script-only. Each fixed tick resumes scheduled coroutines, simulates, then emits frame events. Failure increments simulationFailed and detaches the job. Discard partially synchronized simulations after failure.

Part:ApplyImpulse queues center impulses. Host applyForce accumulates a one-tick force. Default Jolt density is 1000. A 4 × 1 × 2 box receives about 1 unit/s from 8000 impulse units with zero gravity. Host weld and unweld manage up to 256 fixed pairs. Rebuilding a body recreates the joint from current poses. Removing a joint wakes its endpoints. Limitations include internal collisions, per-body velocities, no root selection, no Luau constraint instances and no offset forces. These tests measure engine behavior only. Independent reference measurements remain pending.

## Development and verification

Three independent tracks shared the DataModel and spatial function signatures. The PHYSICS_API list generates validated method wrappers and lookup entries at compile time. The query fixture reuses persistent jobs and labels each script case. Source caching now covers pinned Jolt and Luau with revision and working tree checks. Compare cold and warm runs before claiming speedups.

PR #72 at 6f9086a passed Ubuntu and Windows Actions. Local GCC 14 Release passed all 59 CTest cases, including rotated box and sphere corner cases, script isolation, force accumulation, clock failure and weld removal. Cast distance tolerance is 1e-6 for sphere and block sweeps. Both Actions jobs remain required for this batch. See the attached PR checks for the current commit.
