<p align="center">
  <img src="Resources/EnhancedProjectileSimulator_Icon.svg" width="72" height="72" alt="Enhanced Projectile icon">
</p>

# Enhanced Projectile

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.7%2B-313131?logo=unrealengine)](https://www.unrealengine.com/)
[![StateTree](https://img.shields.io/badge/StateTree-driven-2f855a)](https://dev.epicgames.com/documentation/unreal-engine/overview-of-state-tree-in-unreal-engine)
[![Blueprint](https://img.shields.io/badge/Blueprint-ready-2563eb)](#quick-start)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

Enhanced Projectile is a data-driven Unreal Engine projectile framework built around StateTree behavior, reusable projectile definitions, Blueprint-friendly spawn helpers, pooling, prediction validation, and editor-side simulation tools.

It is intended for gameplay teams that need more than a one-off `ProjectileMovementComponent`: homing shots, bouncing grenades, piercing bolts, scatter fragments, delayed detonation, source/target context, surface-specific responses, and repeatable previews all live in one plugin.

## Highlights

- StateTree-first projectile behavior with a ready task catalog for movement, homing, impact waiting, health, detonation, chained spawns, context reads, and cleanup.
- `UEnhancedProjectileDefinition` data assets that centralize class, StateTree, movement, collision, lifetime, surface response, FX, spawn profiles, network, prediction, and pooling settings.
- `AEnhancedProjectileBase` actor with collision, movement, StateTree, context, damage/effect/surface adapters, health, impact policy, debug snapshots, and pooling lifecycle hooks.
- Blueprint and C++ spawn helpers for direct transforms, components, owner weapon sockets, target actors, spreads, radial bursts, and definition-authored spawn profiles.
- Runtime context payloads that carry owner, weapon, source socket, target, gameplay tags, floats, ints, vectors, names, and objects into Blueprint and StateTree logic.
- Pooling support through `UEnhancedProjectilePoolSubsystem` and per-spawn or per-definition pool settings.
- Client prediction validation support through `UEnhancedProjectilePredictionComponent`.
- Editor simulator under **Window > Enhanced Projectile Simulator** plus a commandlet for repeatable projectile scenario checks.
- 20 sample projectile definitions, Blueprints, and StateTrees in `Content/Samples`.

## Requirements

- Unreal Engine 5.7 or a compatible Unreal Engine 5.x build with the same StateTree APIs.
- A C++ Unreal project. Blueprint-only projects can use the plugin after adding any C++ class or converting to a C++ project.
- Git LFS for sample `.uasset` files.
- Enabled Unreal plugins: StateTree, GameplayStateTree, PropertyBindingUtils, Iris, and Niagara. The plugin descriptor enables these dependencies for the plugin.

## Installation

Clone or copy this repository into your project's plugin folder:

```powershell
cd YourProject/Plugins
git clone https://github.com/HanYe0817/UE5-EnhancedProjectile.git EnhancedProjectile
cd EnhancedProjectile
git lfs pull
```

Then:

1. Regenerate project files.
2. Build your game target from Visual Studio, Rider, or Unreal Build Tool.
3. Open the editor and confirm **Edit > Plugins > Gameplay > Enhanced Projectile** is enabled.
4. Enable **Show Plugin Content** in the Content Browser to inspect `EnhancedProjectile Content/Samples`.

For a deeper setup path, see [Docs/INSTALLATION.md](Docs/INSTALLATION.md).

## Quick Start

1. Create or duplicate a projectile Blueprint based on `AEnhancedProjectileBase`.
2. Create a `UEnhancedProjectileDefinition` data asset.
3. Set `DefaultProjectileClass`, `StateTreeAsset`, movement values, collision radius, impact policy, optional FX, and optional spawn profiles.
4. Create a StateTree using `UEnhancedProjectileStateTreeSchema`.
5. Add tasks such as `SetVelocity`, `WaitImpactOrDistance`, `PlayFX`, `SpawnProjectileBurst`, and `DestroyProjectile`.
6. Spawn from Blueprint with nodes under **Enhanced Projectile|Spawn**, for example `Spawn Enhanced Projectile From Component`.

Minimal C++ spawn example:

```cpp
#include "EnhancedProjectileDefinition.h"
#include "EnhancedProjectileLibrary.h"

FGameplayTagContainer SourceTags;
FGameplayTagContainer PayloadTags;

FEnhancedProjectileSpawnContext Context =
	UEnhancedProjectileLibrary::MakeProjectileSpawnContextFromOwnerWeapon(
		OwnerCharacter,
		WeaponActor,
		TEXT("Muzzle"),
		TargetActor,
		SourceTags,
		PayloadTags);

UEnhancedProjectileLibrary::SetProjectileContextTargetLocation(Context, AimLocation);

FEnhancedProjectileSpawnOptions Options;
Options.bStartStateTree = true;
Options.bForceArmAfterSpawn = true;
Options.bUseProjectilePool = true;
Options.PoolName = TEXT("PrimaryProjectiles");

AEnhancedProjectileBase* Projectile =
	UEnhancedProjectileLibrary::SpawnEnhancedProjectileFromOwnerWeapon(
		this,
		ProjectileDefinition,
		OwnerCharacter,
		WeaponActor,
		TEXT("Muzzle"),
		TargetActor,
		Context,
		Options);
```

See [Docs/QUICK_START.md](Docs/QUICK_START.md) for the full Blueprint and C++ walkthrough.

## Sample Projectiles

The plugin ships with sample definitions, StateTrees, and projectile Blueprints for common patterns:

`Straight`, `WeaponSocketStraight`, `FastTrace`, `GravityArc`, `HomingSeeker`, `LockOnSwarm`, `LockOnSwarmMissile`, `BouncyGrenade`, `StickyDelayedCharge`, `ImpactDetonator`, `AirburstCluster`, `AirburstBomblet`, `ScatterArrow`, `ScatterShard`, `RecallPulseEmitter`, `RecallPulseShard`, `ReturnToSource`, `ShieldPenetrator`, `OwnerStatScaled`, and `ChargedShot`.

Detailed notes are in [Docs/SAMPLES.md](Docs/SAMPLES.md).

## Documentation Map

- [Installation](Docs/INSTALLATION.md): project setup, Git LFS, engine/plugin dependency notes, packaging.
- [Quick Start](Docs/QUICK_START.md): first projectile, Blueprint spawn flow, C++ spawn flow.
- [API Reference](Docs/API_REFERENCE.md): main classes, structs, Blueprint nodes, events, adapters.
- [StateTree Tasks](Docs/STATE_TREE_TASKS.md): task catalog and behavior authoring patterns.
- [Samples](Docs/SAMPLES.md): included sample assets and what each demonstrates.
- [Simulator](Docs/SIMULATOR.md): editor simulator and commandlet workflow.
- [Networking and Pooling](Docs/NETWORKING_AND_POOLING.md): authority, context replication, prediction validation, and pool usage.
- [Troubleshooting](Docs/TROUBLESHOOTING.md): common compile, asset, runtime, and networking issues.
- [Release Checklist](Docs/RELEASE_CHECKLIST.md): checklist for future public releases.
- [HTML guide deck](Docs/EnhancedProjectileGuideDeck.html): slide-style guide included from the source plugin.

## Repository Layout

```text
EnhancedProjectile.uplugin
Source/
  EnhancedProjectile/        Runtime module
  EnhancedProjectileEditor/  Editor simulator and commandlet module
Content/Samples/             Sample Blueprints, definitions, and StateTrees
Resources/                   Editor icon
Docs/                        Public usage guides
```

## Versioning

The current public baseline is `1.0.0`. Future releases should follow semantic versioning:

- Patch: documentation, small fixes, compatible task behavior fixes.
- Minor: new tasks, sample definitions, non-breaking API additions.
- Major: breaking API, asset, or StateTree schema changes.

## Contributing

Issues, examples, fixes, documentation improvements, and new task ideas are welcome. Please read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request.

## License

Enhanced Projectile is available under the [MIT License](LICENSE).
