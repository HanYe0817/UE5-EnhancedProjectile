# Installation

This guide installs Enhanced Projectile into an Unreal Engine project as a project plugin.

## Prerequisites

- Unreal Engine 5.7 or a compatible Unreal Engine 5.x build with matching StateTree APIs.
- A C++ Unreal project.
- Git LFS installed locally.
- A clean project build before adding the plugin is recommended.

## Install as a Project Plugin

```powershell
cd YourProject/Plugins
git clone https://github.com/HanYe0817/UE5-EnhancedProjectile.git EnhancedProjectile
cd EnhancedProjectile
git lfs pull
```

If your project does not have a `Plugins` folder, create it next to your `.uproject` file.

## Enable Dependencies

The plugin descriptor declares these plugin dependencies:

- StateTree
- GameplayStateTree
- PropertyBindingUtils
- Iris
- Niagara

When Unreal asks to enable missing dependencies, accept. If you manage plugins manually, enable them before compiling.

## Build

Regenerate project files, then compile your editor target. From a developer command prompt or PowerShell:

```powershell
& "C:\Path\To\UnrealEngine\Engine\Build\BatchFiles\Build.bat" YourProjectEditor Win64 Development "C:\Path\To\YourProject\YourProject.uproject" -WaitMutex
```

You can also build from Visual Studio, Rider, or the Unreal Editor compile button.

## Verify Installation

1. Open the Unreal Editor.
2. Go to **Edit > Plugins** and search for **Enhanced Projectile**.
3. Enable **Show Plugin Content** in the Content Browser.
4. Open `EnhancedProjectile Content/Samples`.
5. Open **Window > Enhanced Projectile Simulator**.

## Package the Plugin

For distribution testing, use RunUAT:

```powershell
& "C:\Path\To\UnrealEngine\Engine\Build\BatchFiles\RunUAT.bat" BuildPlugin `
  -Plugin="C:\Path\To\YourProject\Plugins\EnhancedProjectile\EnhancedProjectile.uplugin" `
  -Package="C:\Temp\EnhancedProjectile_Package" `
  -Rocket
```

Do not commit packaged `Binaries`, `Intermediate`, or local build output back to this repository.

## Updating

```powershell
cd YourProject/Plugins/EnhancedProjectile
git pull
git lfs pull
```

After updating, regenerate project files and rebuild your project.
