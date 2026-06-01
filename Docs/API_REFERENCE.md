# API Reference

This page summarizes the public API surface most gameplay users touch first.

## Core Runtime Types

| Type | Purpose |
| --- | --- |
| `AEnhancedProjectileBase` | Base projectile actor with collision, movement, StateTree execution, context, health, impact policy, adapters, prediction hooks, and pooling lifecycle. |
| `UEnhancedProjectileDefinition` | Data asset that describes class, StateTree, movement, collision, lifetime, health, surface/target response, FX, spawn profiles, network policy, prediction validation, and pooling defaults. |
| `UEnhancedProjectileMovementComponent` | Projectile movement component with velocity overrides, gravity scale, homing, bounce policy, sweep toggles, interpolation, and movement snapshots. |
| `UEnhancedProjectileStateTreeComponent` | StateTree component specialized for projectiles. |
| `UEnhancedProjectileStateTreeSchema` | StateTree schema for projectile behavior assets. |
| `UEnhancedProjectileSpawnContextComponent` | Actor component that stores and optionally replicates runtime spawn context. |
| `UEnhancedProjectilePoolSubsystem` | World subsystem that acquires, releases, tracks, and reports pooled projectiles. |
| `UEnhancedProjectilePredictionComponent` | Actor component for client predicted impact reporting and server validation callbacks. |
| `UEnhancedProjectileLibrary` | Blueprint function library for context creation, transforms, spawning, runtime parameters, and context access. |

## Projectile Definition

Important `UEnhancedProjectileDefinition` fields:

| Category | Fields |
| --- | --- |
| Class | `DefaultProjectileClass` |
| StateTree | `StateTreeAsset` |
| Movement | `Movement` |
| Collision/Lifetime | `CollisionRadius`, `LifeSeconds`, `bAutoArmOnBeginPlay` |
| Health | `Health` |
| Impact | `ImpactPolicy`, `MaxPierceCount` |
| Responses | `PhysicalSurfaceTags`, `SurfaceResponses`, `TargetResponses` |
| FX | `FX` |
| Spawn | `SpawnProjectiles` |
| Adapters | `DamageAdapterClass`, `EffectAdapterClass`, `SurfaceAdapterClass` |
| Network | `NetworkPolicy`, `ContextReplicationMode`, `Replication` |
| Prediction | `PredictionValidation`, `bSkipClientPredictedDamageAdapterUntilServerValidation` |
| Pooling | `bEnablePoolingByDefault`, `DefaultPoolName`, `DefaultPoolSize` |
| Debug | `DebugTags` |

## Spawn Context

`FEnhancedProjectileSpawnContext` carries launch-time data into projectiles, Blueprints, and StateTrees:

- Owner actor and owner character.
- Weapon/source actor.
- Source component and socket.
- Target actor and target component.
- Source transform and target location.
- Source and payload gameplay tags.
- Float, int, vector, name, and object parameter maps.

Use `UEnhancedProjectileLibrary` helpers to make and mutate context:

- `MakeProjectileSpawnContext`
- `MakeProjectileSpawnContextFromOwnerWeapon`
- `SetProjectileContextSourceTransform`
- `SetProjectileContextTargetLocation`
- `SetProjectileContextFloat`
- `SetProjectileContextInt`
- `SetProjectileContextVector`
- `SetProjectileContextName`
- `SetProjectileContextObject`
- `GetProjectileContextSourceTransform`
- `GetProjectileContextTargetLocation`

## Spawn Options

`FEnhancedProjectileSpawnOptions` controls per-shot behavior:

- Projectile class override.
- Definition application and StateTree override.
- Source adapter object or class.
- Spawn collision handling.
- Whether to set source and target on the projectile.
- Whether to attach a context component.
- Whether to start the StateTree.
- Whether to force arm after spawn.
- Context replication mode.
- Pooling, pool name, and max pool size.
- Owner/projectile ignore rules.
- Initial speed, max speed, gravity, and velocity overrides.
- Movement disable after spawn.
- Homing target assignment.

## Spawn Functions

Common Blueprint/C++ spawn functions:

- `SpawnEnhancedProjectile`
- `SpawnEnhancedProjectileResult`
- `SpawnEnhancedProjectileWithDirection`
- `SpawnEnhancedProjectileFromComponent`
- `SpawnEnhancedProjectileFromActor`
- `SpawnEnhancedProjectileFromOwnerWeapon`
- `SpawnEnhancedProjectileAtTarget`
- `SpawnEnhancedProjectileSpread`
- `SpawnEnhancedProjectileRadialBurst`
- `SpawnEnhancedProjectileFromSpawnInfo`

Use `SpawnEnhancedProjectileResult` when you need failure details through `EEnhancedProjectileSpawnFailureReason`.

## Runtime Parameters

After spawn, context parameters can be changed on the projectile actor:

- `SetProjectileRuntimeFloat`, `GetProjectileRuntimeFloat`
- `SetProjectileRuntimeInt`, `GetProjectileRuntimeInt`
- `SetProjectileRuntimeVector`, `GetProjectileRuntimeVector`
- `SetProjectileRuntimeName`, `GetProjectileRuntimeName`
- `SetProjectileRuntimeObject`, `GetProjectileRuntimeObject`

These are useful for charge values, weapon stats, owner stat scaling, delayed targeting, or scripted phase changes.

## Adapters

Adapters decouple projectile logic from game-specific systems:

| Adapter | Interface methods |
| --- | --- |
| `IEnhancedProjectileDamageAdapter` | `ApplyProjectileDamage`, `CanProjectileDamage`, `GetDamageGameplayTags` |
| `IEnhancedProjectileEffectAdapter` | `PlayProjectileFX`, `SpawnProjectileActor`, `GetEffectGameplayTags` |
| `IEnhancedProjectileSurfaceAdapter` | `GetSurfaceTagsFromHit`, `GetTargetTagsFromHit` |
| `IEnhancedProjectileSourceAdapter` | `BuildProjectileSpawnContext` |
| `IEnhancedProjectileServerValidationAdapter` | `ApplyValidatedPredictedImpact`, `HandleRejectedPredictedImpact` |

Blueprint classes can implement these interfaces and be assigned in definitions or spawn options.

## Editor Types

`UEnhancedProjectileSimulationScenario` is an editor data asset for simulator and commandlet runs. It can describe projectile definition/state tree overrides, source setup, target movement, obstacles, placed actors, and network simulation options.
