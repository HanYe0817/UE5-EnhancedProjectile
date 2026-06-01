# StateTree Tasks

Enhanced Projectile is designed so most projectile behavior is authored as StateTree tasks.

## Setup

1. Create a StateTree asset.
2. Set schema to `UEnhancedProjectileStateTreeSchema`.
3. Use the Enhanced Projectile task structs from the task picker.
4. Assign the StateTree to `UEnhancedProjectileDefinition.StateTreeAsset`.

The schema gives tasks access to the projectile actor and movement component as external data.

## Task Catalog

| Task | Common use |
| --- | --- |
| `FEnhancedProjectileTask_SetVelocity` | Set a direction or velocity at state entry. |
| `FEnhancedProjectileTask_MoveForward` | Continuously move forward for simple custom movement flows. |
| `FEnhancedProjectileTask_CaptureSource` | Store the current source transform for return-to-source or recall behavior. |
| `FEnhancedProjectileTask_ApplyGravityScale` | Change gravity during a phase. |
| `FEnhancedProjectileTask_SetMaxSpeed` | Clamp or boost speed during a phase. |
| `FEnhancedProjectileTask_AcquireTarget` | Resolve a target from context or search settings. |
| `FEnhancedProjectileTask_HomingToTarget` | Enable homing toward the current target. |
| `FEnhancedProjectileTask_ClearHomingTarget` | Disable homing and clear the target component. |
| `FEnhancedProjectileTask_SetBouncePolicy` | Change bounce/friction behavior. |
| `FEnhancedProjectileTask_SetCollisionProfile` | Temporarily set collision profile and optionally restore it on exit. |
| `FEnhancedProjectileTask_WaitTime` | Remain in a state for a duration. |
| `FEnhancedProjectileTask_WaitDistance` | Continue until the projectile has traveled enough distance. |
| `FEnhancedProjectileTask_WaitImpact` | Continue until an impact is recorded. |
| `FEnhancedProjectileTask_WaitImpactOrDistance` | Complete on collision or max distance. |
| `FEnhancedProjectileTask_ReturnToSource` | Steer back to the captured source. |
| `FEnhancedProjectileTask_SpawnProjectilePeriodically` | Spawn child projectiles over time. |
| `FEnhancedProjectileTask_ResetImpactState` | Clear impact state before another phase. |
| `FEnhancedProjectileTask_ArmAfterDelay` | Delay arming so the projectile can leave its owner safely. |
| `FEnhancedProjectileTask_Detonate` | Trigger projectile detonation. |
| `FEnhancedProjectileTask_PlayFX` | Play a named FX entry or reason-based FX. |
| `FEnhancedProjectileTask_ApplyProjectileDamage` | Apply a damage event through the configured damage adapter. |
| `FEnhancedProjectileTask_SetProjectileHealth` | Set projectile health for destructible projectiles. |
| `FEnhancedProjectileTask_WaitProjectileHealthBelow` | Wait until health falls below a threshold. |
| `FEnhancedProjectileTask_WaitProjectileHealthDepleted` | Wait until health is depleted. |
| `FEnhancedProjectileTask_AttachToImpactSurface` | Attach projectile to the hit component or actor after impact. |
| `FEnhancedProjectileTask_SpawnProjectileBurst` | Spawn a burst using a definition spawn profile. |
| `FEnhancedProjectileTask_WaitBounceCount` | Continue until a bounce count is reached. |
| `FEnhancedProjectileTask_ApplyContextFloatToVelocity` | Convert a runtime float parameter, such as charge, into velocity. |
| `FEnhancedProjectileTask_SetTargetFromContext` | Assign target actor/component from spawn context. |
| `FEnhancedProjectileTask_WaitContextPayloadTag` | Gate behavior until context payload tags match. |
| `FEnhancedProjectileTask_DestroyProjectile` | End the projectile lifecycle. |

## Authoring Patterns

### Straight Projectile

```text
Launch
  SetVelocity
  WaitImpactOrDistance
Impact
  PlayFX
  DestroyProjectile
```

### Bouncing Grenade

```text
Launch
  SetBouncePolicy
  SetVelocity
  WaitBounceCount
Fuse
  WaitTime
  Detonate
  PlayFX
  DestroyProjectile
```

### Airburst Cluster

```text
Launch
  SetVelocity
  WaitTime
Airburst
  SpawnProjectileBurst
  PlayFX
  DestroyProjectile
```

### Recall Projectile

```text
Launch
  CaptureSource
  SetVelocity
  WaitImpactOrDistance
Return
  ReturnToSource
  WaitDistance
  DestroyProjectile
```

## Practical Tips

- Keep one StateTree focused on one projectile archetype. Prefer data asset variants for tuning.
- Use context parameters for weapon-specific values such as charge, accuracy, damage scale, owner stats, or elemental tags.
- Use `ResetImpactState` before a second travel phase if the projectile should continue after an impact.
- Use `ArmAfterDelay` when a projectile spawns close to the owner or weapon mesh.
- Use `PlayFX` from StateTree when visual/audio effects should be part of deterministic behavior.
- Use adapters for project-specific damage, gameplay effects, physical surface tags, and target tags.
