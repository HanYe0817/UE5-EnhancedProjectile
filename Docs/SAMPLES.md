# Samples

Sample assets live in `Content/Samples`. Enable **Show Plugin Content** in the Content Browser to see them.

Each sample usually has three assets:

- `BP_EP_*Projectile`: projectile Blueprint.
- `DA_EP_*`: projectile definition.
- `ST_EP_*`: StateTree behavior.

## Included Samples

| Sample | Demonstrates |
| --- | --- |
| `Straight` | Basic forward shot, impact wait, and cleanup. |
| `WeaponSocketStraight` | Launching from a weapon/socket source context. |
| `FastTrace` | High-speed projectile tuning and fast collision response. |
| `GravityArc` | Gravity-driven ballistic arc. |
| `HomingSeeker` | Target acquisition and homing movement. |
| `LockOnSwarm` | Multi-projectile or chained lock-on behavior. |
| `LockOnSwarmMissile` | Child missile behavior for lock-on swarms. |
| `BouncyGrenade` | Bounce policy, fuse timing, and detonation flow. |
| `StickyDelayedCharge` | Impact attachment and delayed action after contact. |
| `ImpactDetonator` | Immediate impact-based detonation. |
| `AirburstCluster` | Timed airburst that spawns child projectiles. |
| `AirburstBomblet` | Child bomblet behavior for cluster shots. |
| `ScatterArrow` | Impact or timed scatter behavior. |
| `ScatterShard` | Child shard behavior. |
| `RecallPulseEmitter` | Projectile that emits recall/return child behavior. |
| `RecallPulseShard` | Recall shard behavior. |
| `ReturnToSource` | Captures source and returns to it after a phase. |
| `ShieldPenetrator` | Pierce or target-response-oriented projectile. |
| `OwnerStatScaled` | Runtime context values that scale projectile behavior. |
| `ChargedShot` | Charge parameter applied to speed or behavior. |

## How to Explore Samples

1. Open `DA_EP_Straight`.
2. Note its projectile class, movement values, StateTree asset, and impact policy.
3. Open `ST_EP_Straight` and inspect the task flow.
4. Duplicate the `DA_`, `ST_`, and `BP_` assets into your game content folder before modifying them.

## Recommended Learning Order

1. `Straight`
2. `WeaponSocketStraight`
3. `GravityArc`
4. `BouncyGrenade`
5. `HomingSeeker`
6. `AirburstCluster`
7. `ReturnToSource`
8. `OwnerStatScaled`
9. `ChargedShot`

This order moves from basic spawn/movement into StateTree branching, context payloads, and child projectile composition.
