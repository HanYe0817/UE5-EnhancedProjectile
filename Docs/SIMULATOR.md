# Simulator

Enhanced Projectile includes an editor module for previewing definitions and StateTrees without wiring a full weapon or combat scenario.

## Open the Simulator

In the Unreal Editor:

```text
Window > Enhanced Projectile Simulator
```

The simulator opens a nomad tab named **Enhanced Projectile Simulator**.

## Scenario Assets

Create a data asset of class `UEnhancedProjectileSimulationScenario` when you want repeatable previews.

Scenario data can describe:

- Projectile definition and StateTree override.
- Source actor, mesh, animation, socket, and spawn offset.
- Target actors, movement mode, speed, orbit settings, and transform.
- Obstacles and placed actors.
- Network simulation options.

## Commandlet

The editor module also provides `EnhancedProjectileSimulateScenario`.

Example:

```powershell
& "C:\Path\To\UnrealEngine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "C:\Path\To\YourProject\YourProject.uproject" `
  -run=EnhancedProjectileSimulateScenario `
  -Scenario="/Game/Projectiles/Scenarios/DA_EP_TestScenario.DA_EP_TestScenario" `
  -Steps=180 `
  -Output="C:\Temp\EnhancedProjectileScenario.jsonl" `
  -unattended -nop4 -nosplash
```

Common arguments:

| Argument | Meaning |
| --- | --- |
| `Scenario=` | Load a `UEnhancedProjectileSimulationScenario` asset. |
| `Definition=` | Simulate directly from a projectile definition asset. |
| `CompareDefinition=` | Load a comparison definition for side-by-side scenario checks. |
| `StateTree=` | Override StateTree asset. |
| `Preset=` | Use a built-in preset such as `OpenRange`. |
| `Output=` | Write per-frame JSON lines to a file. |
| `Steps=` | Number of simulation steps. |
| `DamageStep=` | Step index where commandlet applies damage. |
| `DamageAmount=` | Damage value to apply at `DamageStep`. |
| `Health=` | Initial projectile health override. |

## Output

The commandlet can write frame data including:

- Frame index and time.
- Live and spawned projectile counts.
- Location and velocity.
- Distance traveled.
- Armed and impact state.
- Health state.
- Bounce count.
- Surface, target, and response tags.

Use this in CI or local regression checks when changing StateTrees, definitions, or gameplay tuning.
