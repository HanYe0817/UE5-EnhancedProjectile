# Quick Start

This walkthrough creates a basic StateTree-driven projectile and fires it from a component or weapon socket.

## 1. Create a Projectile Blueprint

1. Create a Blueprint class derived from `AEnhancedProjectileBase`.
2. Name it `BP_MyProjectile`.
3. Adjust visuals, collision, and any custom Blueprint events you need.
4. Use the inherited components:
   - `CollisionComponent`
   - `ProjectileMovementComponent`
   - `StateTreeComponent`
   - `SpawnContextComponent`

You can duplicate `Content/Samples/BP_EP_StraightProjectile` when you want a working starting point.

## 2. Create a Projectile Definition

Create a data asset of class `UEnhancedProjectileDefinition`.

Recommended first values:

| Property | Suggested value |
| --- | --- |
| `DefaultProjectileClass` | `BP_MyProjectile` |
| `StateTreeAsset` | Your projectile StateTree |
| `Movement.InitialSpeed` | `2500` |
| `Movement.MaxSpeed` | `2500` |
| `CollisionRadius` | `5` |
| `LifeSeconds` | `5` |
| `bAutoArmOnBeginPlay` | `true` |
| `ImpactPolicy` | `Stop` |
| `NetworkPolicy` | `ServerAuthority` |
| `ContextReplicationMode` | `Minimal` |

## 3. Create a StateTree

1. Create a new StateTree asset.
2. Set its schema to `UEnhancedProjectileStateTreeSchema`.
3. Add a simple flow:
   - `SetVelocity`: uses the projectile forward vector and definition movement values.
   - `WaitImpactOrDistance`: waits for either collision or a max travel distance.
   - `PlayFX`: optional impact or expire effect.
   - `DestroyProjectile`: finishes the projectile lifecycle.

The schema exposes projectile actor and movement component external data, so the task library can operate without custom Blueprint glue.

## 4. Fire from Blueprint

Use these Blueprint nodes:

1. `Make Projectile Spawn Context From Owner Weapon`
2. Optional setters such as `Set Projectile Context Target Location` or `Set Projectile Context Float`
3. `Spawn Enhanced Projectile From Component`, `Spawn Enhanced Projectile From Owner Weapon`, or `Spawn Enhanced Projectile At Target`

Typical Blueprint data flow:

```text
Owner Character + Weapon Actor + Muzzle Socket
  -> Make Projectile Spawn Context From Owner Weapon
  -> Set Projectile Context Target Location
  -> Spawn Enhanced Projectile From Owner Weapon
```

Use `FEnhancedProjectileSpawnOptions` to override spawn behavior:

- `bStartStateTree`: start behavior immediately.
- `bForceArmAfterSpawn`: arm even if the definition does not auto-arm.
- `bUseProjectilePool`: acquire from the pool subsystem.
- `bTargetBecomesHomingTarget`: use the target actor/component for homing.
- `ContextReplicationMode`: choose how much context is replicated.

## 5. Fire from C++

```cpp
#include "EnhancedProjectileBase.h"
#include "EnhancedProjectileDefinition.h"
#include "EnhancedProjectileLibrary.h"

void AMyWeapon::Fire(ACharacter* OwnerCharacter, AActor* TargetActor, FVector AimLocation)
{
	if (!ProjectileDefinition || !OwnerCharacter)
	{
		return;
	}

	FGameplayTagContainer SourceTags;
	FGameplayTagContainer PayloadTags;

	FEnhancedProjectileSpawnContext Context =
		UEnhancedProjectileLibrary::MakeProjectileSpawnContextFromOwnerWeapon(
			OwnerCharacter,
			this,
			TEXT("Muzzle"),
			TargetActor,
			SourceTags,
			PayloadTags);

	UEnhancedProjectileLibrary::SetProjectileContextTargetLocation(Context, AimLocation);
	UEnhancedProjectileLibrary::SetProjectileContextFloat(Context, TEXT("Charge"), CurrentCharge);

	FEnhancedProjectileSpawnOptions Options;
	Options.bStartStateTree = true;
	Options.bForceArmAfterSpawn = true;
	Options.bTargetBecomesHomingTarget = IsValid(TargetActor);

	AEnhancedProjectileBase* Projectile =
		UEnhancedProjectileLibrary::SpawnEnhancedProjectileFromOwnerWeapon(
			this,
			ProjectileDefinition,
			OwnerCharacter,
			this,
			TEXT("Muzzle"),
			TargetActor,
			Context,
			Options);

	if (Projectile)
	{
		Projectile->OnProjectileImpact.AddDynamic(this, &AMyWeapon::HandleProjectileImpact);
	}
}
```

## 6. Listen for Projectile Events

`AEnhancedProjectileBase` exposes Blueprint-assignable events:

- `OnProjectileArmed`
- `OnProjectileImpact`
- `OnBeforeImpactPolicy`
- `OnAfterImpactPolicy`
- `OnProjectileDamaged`
- `OnProjectileHealthChanged`
- `OnProjectileHealthDepleted`
- `OnProjectileDetonated`
- `OnProjectileExpired`
- `OnSpawnContextApplied`
- `OnProjectilePooledActivated`
- `OnProjectilePooledDeactivated`
- `OnPredictedImpactSubmitted`

Use these events for gameplay effects, camera shake, analytics, sound, or weapon-specific reactions.
