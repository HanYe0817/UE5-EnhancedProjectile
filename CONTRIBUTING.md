# Contributing

Thank you for helping improve Enhanced Projectile.

## Good Contributions

- Bug fixes with a minimal reproduction.
- New StateTree tasks that solve a reusable projectile behavior.
- Sample definitions that teach a clear pattern.
- Documentation fixes or better setup guidance.
- Compatibility fixes for newer Unreal Engine releases.

## Development Setup

1. Clone the repository into `YourProject/Plugins/EnhancedProjectile`.
2. Run `git lfs pull`.
3. Regenerate project files.
4. Build the project editor target.
5. Open the editor and verify the simulator opens from **Window > Enhanced Projectile Simulator**.

## Pull Request Checklist

- Keep changes focused.
- Do not commit `Binaries`, `Intermediate`, `Saved`, local packages, or IDE files.
- Update docs when public API, StateTree tasks, samples, or workflow changes.
- Add or update automation tests when behavior changes.
- Confirm sample assets still load.
- Include Unreal Engine version and platform tested in the pull request description.

## Coding Style

- Follow the surrounding Unreal C++ style.
- Prefer Blueprint-friendly APIs only when they are useful to gameplay users.
- Keep project-specific damage, ability, inventory, and effect logic behind adapters.
- Avoid adding hard dependencies on a game project.

## Reporting Issues

Please include:

- Unreal Engine version.
- Plugin version or commit hash.
- Platform.
- Reproduction steps.
- Expected result.
- Actual result.
- Logs or screenshots when helpful.
