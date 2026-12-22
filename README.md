# AutopsySimulator

Unreal Engine 5.9 C++ project for Windows.

## Setup
Install UE 5.9, Visual Studio 2022 with Game development with C++ and Windows SDK, Git and Git LFS.
Run git lfs install, clone the private repository, and run git lfs pull.
Open AutopsySimulator.uproject. Generate Visual Studio project files if needed. Build AutopsySimulatorEditor, Win64, Development.
The default map is /Game/Clinic/L_Night.

## Collaboration
Use main for stable builds, develop for integration, and feature/<name> or fix/<name> for individual human or AI tasks. Branch from develop and use pull requests. Coordinate map and asset edits before changing binary files: git lfs lock Content/path/file.uasset, then unlock after merge. Keep changes small, test them and avoid committing generated files. Review asset permissions before importing new third-party content.
Sync with git pull --ff-only. Revert published commits with git revert <commit> and a pull request. Never force-push shared branches.

## Assets
See Docs/Credits.csv and Docs/ThirdParty. The private repo contains source assets only where redistribution is documented. Rain and distant thunder assets are intentionally excluded pending source-license confirmation; local originals remain available. Obtain cleared copies separately before full audio verification.
