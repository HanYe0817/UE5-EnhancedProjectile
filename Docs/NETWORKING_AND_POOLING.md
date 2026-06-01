# Networking and Pooling

Enhanced Projectile includes network policy fields, context replication controls, client prediction validation, and pooling support.

## Network Policy

`UEnhancedProjectileDefinition.NetworkPolicy` controls the expected authority model. The default is `ServerAuthority`.

Recommended baseline:

- Spawn authoritative gameplay projectiles on the server.
- Replicate only the context needed by remote clients.
- Use prediction validation only for shots where client responsiveness matters.
- Keep cosmetic-only client effects separate from authoritative damage.

## Context Replication

`EEnhancedProjectileContextReplicationMode` controls how much spawn context is replicated through `UEnhancedProjectileSpawnContextComponent`.

Use `Minimal` for common gameplay. Store only values remote machines need for visuals, target resolution, or gameplay decisions.

Use richer context replication sparingly because object references and payload maps can become expensive or invalid across clients.

## Prediction Validation

`UEnhancedProjectilePredictionComponent` supports predicted impact reporting:

- `SubmitPredictedImpact`
- `ValidatePredictedImpactReport`
- `ProcessPredictedImpactReport`
- `SetValidationAdapter`
- Server RPC: `ServerSubmitPredictedImpact`
- Client RPC: `ClientReceivePredictedImpactValidation`

Relevant events:

- `OnServerPredictedImpactAccepted`
- `OnServerPredictedImpactRejected`
- `OnClientPredictedImpactValidationReceived`

Implement `IEnhancedProjectileServerValidationAdapter` when your game needs custom accepted/rejected behavior.

## Pooling

Pooling can be enabled per definition or per spawn:

- Definition fields: `bEnablePoolingByDefault`, `DefaultPoolName`, `DefaultPoolSize`.
- Spawn options: `bUseProjectilePool`, `PoolName`, `MaxPoolSize`.

`UEnhancedProjectilePoolSubsystem` exposes:

- `ReleaseProjectile`
- `RegisterProjectile`
- `UnregisterProjectile`
- `GetPoolStats`
- `IsProjectileTracked`

`AEnhancedProjectileBase` exposes:

- `ResetForReuse`
- `ActivateFromPool`
- `DeactivateForPool`
- `OnProjectilePooledActivated`
- `OnProjectilePooledDeactivated`

## Pooling Checklist

- Reset temporary Blueprint variables in `OnProjectilePooledActivated` or after `ResetForReuse`.
- Clear any timers, latent actions, or Niagara/audio loops when deactivating.
- Do not assume `BeginPlay` runs for every reused shot.
- Avoid storing stale target/source references after release.
- Use pool names to separate weapon families or projectile archetypes.

## Recommended Multiplayer Flow

1. Client requests fire.
2. Server validates weapon, ammo, cooldown, and target data.
3. Server builds `FEnhancedProjectileSpawnContext`.
4. Server spawns projectile with `SpawnEnhancedProjectile...`.
5. Clients receive replicated projectile and minimal context.
6. Optional client prediction report is submitted.
7. Server validates predicted impact and notifies the client of accepted/rejected result.
