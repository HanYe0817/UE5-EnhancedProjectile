# Release Checklist

Use this checklist before publishing a new release.

## Code

- Build the plugin with RunUAT `BuildPlugin`.
- Compile in a clean C++ project.
- Confirm no `Binaries`, `Intermediate`, `Saved`, or local logs are staged.
- Run available automation tests.
- Open the editor once after build to verify module load.

## Assets

- Run `git lfs status`.
- Confirm `.uasset` files are tracked by Git LFS.
- Open sample definitions and StateTrees after a clean clone.
- Verify sample asset names still match documentation.

## Documentation

- Update `EnhancedProjectile.uplugin` `VersionName`.
- Update `CHANGELOG.md`.
- Update README feature list if API changes.
- Update `Docs/API_REFERENCE.md` for new public classes or Blueprint nodes.
- Update `Docs/STATE_TREE_TASKS.md` for new tasks.
- Update screenshots or guide deck if simulator UI changes.

## GitHub

- Tag the release, for example `v1.0.1`.
- Attach a packaged plugin zip if desired.
- Keep repository topics current: `unreal-engine`, `ue5`, `projectile`, `statetree`, `gameplay`, `blueprint`, `cpp`, `plugin`.
- Confirm the repository description explains the plugin in one sentence.

## Smoke Test

1. Clone into a fresh project.
2. Run `git lfs pull`.
3. Regenerate project files.
4. Build the editor target.
5. Open `Window > Enhanced Projectile Simulator`.
6. Inspect `Content/Samples`.
7. Spawn `DA_EP_Straight` from a test actor or Blueprint.
