# Troubleshooting

## Plugin Does Not Compile

Check that these plugins are enabled:

- StateTree
- GameplayStateTree
- PropertyBindingUtils
- Iris
- Niagara

Regenerate project files after enabling dependencies.

## Sample Assets Are Missing

Run:

```powershell
git lfs pull
```

Then restart the Unreal Editor and enable **Show Plugin Content**.

## StateTree Tasks Do Not Appear

Confirm the StateTree asset uses `UEnhancedProjectileStateTreeSchema`. If the schema is not set, the projectile external data and tasks may not show as expected.

## Projectile Spawns but Does Not Move

Check:

- The definition has a `StateTreeAsset`.
- Spawn options have `bStartStateTree = true`.
- The StateTree contains a velocity or movement task.
- The projectile is armed if the behavior expects armed state.
- `bDisableMovementAfterSpawn` is not enabled in spawn options.

## Projectile Immediately Hits the Owner

Use:

- `FEnhancedProjectileSpawnOptions.bOwnerIgnoresProjectile = true`
- `FEnhancedProjectileSpawnOptions.bProjectileIgnoresOwner = true`
- `ArmAfterDelay` StateTree task.
- A muzzle socket offset outside the owner's collision.

## Homing Does Not Work

Check:

- The context has a valid target actor or target component.
- `bTargetBecomesHomingTarget` is enabled in spawn options, or the StateTree runs `AcquireTarget` and `HomingToTarget`.
- Homing acceleration is high enough for projectile speed.

## Pool Reuse Leaves Old State

Reset custom variables on pooled activation/deactivation. `BeginPlay` is not a per-shot initialization point when an actor is reused.

## Prediction Validation Rejects Expected Hits

Review:

- Validation tolerances in `FEnhancedProjectilePredictionValidationConfig`.
- Server/client time differences.
- Collision channels used by the predicted trace.
- Whether client-predicted damage is intentionally skipped until server validation.

## Commandlet Cannot Load Assets

Use full Unreal object paths:

```text
/Game/Projectiles/DA_MyProjectile.DA_MyProjectile
```

For plugin sample assets, include the plugin mount path shown by the editor's Copy Reference action.
