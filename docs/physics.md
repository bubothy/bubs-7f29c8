# Phase 5 physics

## Dynamics in v0.5.20-alpha

### Assembly inertia and load response

Each welded component has a mass-weighted center and a symmetric world inertia tensor. The engine rotates each box's principal moments into world space and adds the parallel-axis contribution. It sums pending center and angular impulses, solves for one change in spin using an LDLᵀ factorization, then gives each member its share of translation, orbital motion and spin. An anchored member absorbs queued impulses. The solver uses the same tensor for angular movers, offset alignment and axial spring response. Fixed joints still connect distinct Jolt contact bodies. This does not provide compound-body contact resolution or exact gyroscopic dynamics.

### Movers

LinearVelocity supports Vector, Line and Plane modes through Enum.VelocityConstraintMode. Projection leaves uncontrolled axes free. The plane uses a normalized primary axis and a perpendicularized secondary axis. Parallel tangents produce no drive. Vector2.new supplies PlaneVelocity and MaxPlanarAxesForce with X, Y, Magnitude and equality.

```lua
local part = Instance.new("Part", workspace)
local mover = Instance.new("LinearVelocity", part)
mover.Attachment0 = Instance.new("Attachment", part)
mover.VelocityConstraintMode = Enum.VelocityConstraintMode.Plane
mover.PrimaryTangentAxis = Vector3.new(1, 0, 0)
mover.SecondaryTangentAxis = Vector3.new(0, 0, 1)
mover.PlaneVelocity = Vector2.new(8, 3)
mover.ForceLimitMode = Enum.ForceLimitMode.PerAxis
mover.MaxPlanarAxesForce = Vector2.new(60000, 120000)
```

Line uses MaxForce. Vector and Plane also accept per-axis caps. AlignPosition supports MaxAxesForce, ForceRelativeTo and ApplyAtCenterOfMass. Two-attachment AlignPosition and AlignOrientation accept ReactionForceEnabled and ReactionTorqueEnabled respectively. AngularVelocity reactions require RelativeTo set to Attachment1. Dynamic partners receive opposite loads. Static supports absorb the reaction. Duplicate reactions within one welded component are skipped. RigidityEnabled uses one-tick tracking with finite safety caps. It remains an approximation. ForceLimitsEnabled=false also retains a host cap of 10¹².

### Contact and sleep lifecycle

After each successful fixed step the host reads Jolt's contact cache, keeps resting pairs whose inactive body IDs are unchanged, and publishes a sorted part-ID snapshot. Noncollidable parts act as sensors and retain collision group and pair filtering. Both parts must have CanTouch enabled. GetTouchingParts reads the last published snapshot. Contact detection is discrete and the pair scan is quadratic at the 256-body limit.

The VM compares snapshots and dispatches TouchEnded before Touched, then scheduled tasks and heartbeat. The connect-only signals receive the other part. Events share the frame interrupt budget. Removed endpoints are skipped and their connections close on the next emit. Toggling CanTouch can end or restart a reported contact without moving either part. Direct native steps without intervening VM emissions coalesce. The standard EngineClock path emits once per simulated tick.

Sleeping (read-only), AllowSleep and WakeUp() are experimental engine extensions. Sleeping reflects Jolt activity after writeback. Anchored parts report false. Dynamic sensors stay active under Jolt's sensor policy. Gravity changes, queued impulses, explicit wake requests and lost supports wake affected bodies. Disabling AllowSleep keeps a dynamic body active. Rebuilding the world can wake unrelated components.

### Verification targets

The inertia regression checks a rotated unequal-mass pair and momentum reconstruction. Two unit cubes at ±2 studs with 5000 angular impulse units about Z should spin at 0.6 ± 0.01 rad/s. Mover regressions exercise projections, independent limits and reaction balance. Contact regressions verify one start across 180 ticks, support removal, sleep controls, disconnects, a nonblocking sensor crossing and impulse wake. These are independent engine tests. Platform equivalence remains unmeasured.

## Frames and mechanisms in v0.5.19-alpha

### Transform convention

Frame stores a translation and three right-handed orthonormal columns (right, up, back). LookVector is negative back. Composition applies the right operand first. Angles are radians in CFrame operations. Part and attachment Orientation values retain the bridge's degree convention (Rz Ry Rx). Part.CFrame converts to that storage convention. Rotated box casts and overlap queries use the same basis as the target part. Sweeps translate without changing orientation.

World-backed sessions provide CFrame.identity, new (including quaternion and row-major component overloads), lookAt, lookAlong, fromMatrix, fromAxisAngle, fromRotationBetweenVectors, Angles, fromOrientation and Euler constructors. The six Enum.RotationOrder permutations work with fromEulerAngles and ToEulerAngles. At gimbal lock the last rotation is set to zero. Methods include inverse, point/vector/frame transforms, basis and component reads, axis-angle extraction, Lerp, AngleBetween, FuzzyEq and Orthonormalize. Inputs must represent finite rigid transforms. Scale, reflection and shear are rejected. Enum values remain string-backed.

### Attachment lifecycle

An Attachment stores a local CFrame. Position, Orientation, Axis and SecondaryAxis have matching World-prefixed properties, as does CFrame itself. World writes convert through the inverse parent transform. GetConstraints lists live referencing mechanisms, including disabled ones. To participate in simulation, required attachments must be direct children of Workspace parts and the enabled constraint must descend from Workspace. Two-body connections require different parts. Active reports eligibility. A pair of anchored parts receives no solver joint.

```lua
local function pivot(part, worldFrame)
    local attachment = Instance.new("Attachment", part)
    attachment.WorldCFrame = worldFrame
    return attachment
end

local base = Instance.new("Part", workspace)
base.Anchored = true
local arm = Instance.new("Part", workspace)
arm.Position = Vector3.new(0, -3, 0)
local joint = Instance.new("HingeConstraint", workspace)
joint.Attachment0 = pivot(base, CFrame.new(0, -1, 0))
joint.Attachment1 = pivot(arm, CFrame.new(0, -1, 0))
joint.LimitsEnabled = true
joint.ActuatorType = Enum.ActuatorType.Servo
joint.TargetAngle = 25
joint.AngularSpeed = 2
joint.ServoMaxTorque = 10000000
```

The host still supplies the EngineClock simulation callback. Each tick resolves instance IDs to part-local frames, applies queued impulses, updates solver inputs, then advances Jolt. Removing a body releases its joints first. Unchanged hinge and distance joints survive ticks. Settings or endpoint changes recreate the affected joint. All loads use the existing 60 Hz box model.

| Class | Implemented behavior |
| --- | --- |
| HingeConstraint | Attachment X axis and Y reference. Limits and CurrentAngle in degrees. Free rotation, torque-limited velocity motor and speed-limited servo. Motor velocity and servo speed in radians per second. |
| SpringConstraint | FreeLength, Stiffness, Damping and MaxForce. Implicit axial force at the two points with optional Jolt min/max distance limits. CurrentLength reads live endpoints. |
| VectorForce | Continuous Force at Attachment0 or the body center. |
| LinearVelocity and AngularVelocity | Per-tick velocity feedback with scalar MaxForce or MaxTorque. |
| AlignPosition and AlignOrientation | OneAttachment world target or TwoAttachment tracking. Speed and load limits plus proportional response. |

Vector force and velocity targets can be relative to World, Attachment0 or Attachment1. The v0.5.20-alpha section above extends the original one-sided mover controls. Nonrigid response is capped at 30 per second for stability. Zero-width hinges use a small nonzero interval. Neither the new API surface nor these regression targets establish full platform parity.

### Regression targets

The luau_frame test exercises transforms, all six rotation orders, half-turn interpolation, invalid inputs and oriented queries. The luau_mechanism test steps real jobs through a 30° motor stop (±2°), a −10° servo target (±1°), a spring settling at two studs (±0.02), hard distance stops, disabled links, deleted attachments, reference frames and both alignment modes. Check both operating systems before merging.

## Welded assemblies in v0.5.18-alpha

World-backed Luau sessions support WeldConstraint and NoCollisionConstraint. Part0 and Part1 accept distinct live parts in the same world or nil. Enabled defaults to true. Active is a read-only eligibility check requiring both endpoints and the constraint in Workspace. Destroyed endpoints read as nil. Parent accepts live instances, including ServerStorage for deactivation.

```lua
local a = Instance.new("Part", workspace)
local b = Instance.new("Part", workspace)
b.Position = Vector3.new(6, 0, 0)
local joint = Instance.new("WeldConstraint", workspace)
joint.Part0 = a
joint.Part1 = b
b.RootPriority = 10
assert(joint.Active and a:GetRootPart() == b)
a:ApplyImpulse(Vector3.new(0, a.AssemblyMass, 0))
```

Queries see the current graph immediately. Before the next host-driven tick, WorldPhysics compares canonical edge sets, discards stale contacts on changes and forms a spanning forest. Duplicate pairs and cycles cannot add redundant fixed joints. Jolt subgroup filters suppress contacts within connected components and between explicit NoCollisionConstraint pairs. Named collision rules still apply. Spatial queries remain independent of pair exclusions.

- GetConnectedParts defaults to immediate welded neighbors. Passing true walks the component. GetRootPart and AssemblyRootPart prefer anchored members, then higher RootPriority (integer −127 to 127), then the smallest live ID.
- GetMass uses box volume times density 1000. AssemblyMass is infinite for anchored components. AssemblyCenterOfMass and linear velocity use finite mass weights. Angular velocity uses the root. GetVelocityAtPosition includes the rotational term. Velocity setters validate the entire field before updating any member.
- ApplyImpulse distributes a center impulse by member mass. ApplyImpulseAtPosition adds the moment about the current center. ApplyAngularImpulse queues angular input on the selected body. The solver transmits rotation through fixed joints. Loads are consumed once. Changing connections between submission and simulation can change the receiving assembly.
- World-backed sessions disable Luau safe-environment import caching because later chunks can change global instance properties after load. The sandbox, library protections and interrupt limits remain in place. Standalone sessions retain their prior configuration.

### Limits and verification

These are constrained box bodies. The shared tensor for impulses and controllers was added in v0.5.20-alpha. Multiple anchors stay in one logical component. Root selection omits massless parts and legacy size heuristics. Rebuilding bodies recaptures current relative poses and can wake unrelated bodies. Direct host weld pairs participate in the solver only. Use instance constraints for script-visible topology. Streaming and network ownership remain open. See v0.5.19-alpha for attachment-based constraints. Graph queries scan the registry and pair filtering can cost quadratic time at the 256-body cap.

The luau_assemblies CTest drives real Luau jobs through the 60 Hz clock. It checks cyclic and duplicate links, root precedence, failed writes, reparenting, release, destruction, collision exclusion and restoration, and angular impulse response. With gravity disabled, three 1000-unit boxes receiving a 3000-unit center impulse move 0.1 ± 0.002 studs in six ticks. These are engine regression targets, pending independent platform comparison.

## v0.5.17-alpha baseline and script contract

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

Raycast, Spherecast and Blockcast return nil or a read-only table with Instance, Position, Normal and Distance. Direction includes travel length. Initial intersections and zero travel are skipped. GetPartBoundsInBox and GetPartBoundsInRadius use OverlapParams with MaxParts (zero means unlimited). Results follow ascending instance IDs. Both parameter types snapshot up to 256 filter roots, include descendants, and support RespectCanCollide. Enum values are strings. IgnoreWater is stored for future terrain support. The v0.5.19-alpha frame implementation adds oriented query boxes.

Queries scan current Workspace descendants, including edits before simulation. A separating-axis interval test handles moving boxes. Sphere sweeps solve distance to the nearest box feature over intervals delimited by face planes. Native WorldPhysics raycasts retain Jolt's synchronized poses. Differences at edges, grazing hits and initial contact need additional reference measurements. Linear scans plus ancestry checks suit small trusted test scenes only.

## Simulation ownership

Keep PhysicsLibrary alive across all worlds. Create one WorldPhysics per simulated job and pass a callback to EngineClock::advance(seconds, callback) that selects the matching world by job ID and returns its step() result. Destroy the bridge before retiring its job. The default overload remains script-only. Each fixed tick resumes scheduled coroutines, simulates, then emits frame events. Failure increments simulationFailed and detaches the job. Discard partially synchronized simulations after failure.

Part:ApplyImpulse queues center impulses. Host applyForce accumulates a one-tick force. Default Jolt density is 1000. A 4 × 1 × 2 box receives about 1 unit/s from 8000 impulse units with zero gravity. Host weld and unweld manage up to 256 fixed pairs. Rebuilding a body recreates the joint from current poses. Removing a joint wakes its endpoints. The v0.5.18-alpha section above supersedes the original assembly limitations. These tests measure engine behavior only. Independent reference measurements remain pending.

## Development and verification

Three independent tracks shared the DataModel and spatial function signatures. The PHYSICS_API list generates validated method wrappers and lookup entries at compile time. The query fixture reuses persistent jobs and labels each script case. Source caching now covers pinned Jolt and Luau with revision and working tree checks. Compare cold and warm runs before claiming speedups.

PR #72 at 6f9086a passed Ubuntu and Windows Actions. Local GCC 14 Release passed all 59 CTest cases, including rotated box and sphere corner cases, script isolation, force accumulation, clock failure and weld removal. Cast distance tolerance is 1e-6 for sphere and block sweeps. Both Actions jobs remain required for this batch. See the attached PR checks for the current commit.
