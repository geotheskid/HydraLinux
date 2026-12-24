# HydraLinux

**Experimental Linux-native compatibility research and Vulkan runtime foundation for CachyOS/NVIDIA, distributed as an auto-updating AppImage.**

HydraLinux provides a generic launcher for user-selected Windows executables, a Vulkan presentation test, and a metadata-only interface for user-selected data. It is not currently a playable GTA port.

> No proprietary game executable, copyrighted assets, console decryption keys, DRM circumvention, or game-specific copyrighted code is included. The launcher does not bypass licensing or protection checks. A file selection does not prove ownership or guarantee compatibility.

## Current implementation

- C++20 Linux runtime foundation and Vulkan GPU diagnostics.
- **Linux AppImage packaging:** every push to `main` produces a downloadable AppImage build artifact; version tags (`v*`) publish a GitHub Release containing the AppImage and `SHA256SUMS`.
- **Automatic AppImage updates:** when launched as an installed AppImage, HydraLinux checks the latest GitHub Release, downloads the matching AppImage, verifies its SHA-256 checksum, and safely swaps the installed file. Restart the app after the update message to run the new version. Updates require write permission to the AppImage folder and an internet connection.
- Interactive Vulkan swapchain test with frame submission, presentation, resize handling, and FPS estimate.
- **Generic Windows game launcher:** opens a native file picker (Zenity or KDialog), accepts an existing `.exe`, creates a HydraLinux compatibility prefix, and launches through detected Steam Proton or Wine.
- Set `HYDRALINUX_PROTON=/path/to/proton` to select a Proton script explicitly.
- Metadata-only asset inventory; CMake/Ninja build and CI tests.

The Vulkan window test is not yet a 3D renderer. The launcher is a generic Proton/Wine frontend, not an emulator or game compatibility guarantee. Some games require their official store client, online services, or anti-cheat support and may not work when launched directly.

## AppImage and GitHub updates

GitHub Actions builds an x86_64 `.AppImage` on every push to `main` and updates the `nightly` prerelease. Version tags such as `v0.5.0` publish versioned GitHub Releases. The AppImage contains update metadata for the nightly GitHub release; apply an update with the upstream AppImageUpdate tool:

```bash
appimageupdatetool ./HydraLinux-x86_64.AppImage
```

This currently uses the AppImageUpdate utility; HydraLinux does not silently self-update from inside the app yet. See [docs/APPIMAGE_UPDATES.md](docs/APPIMAGE_UPDATES.md).

## Build on CachyOS

```bash
sudo pacman -Syu
sudo pacman -S --needed base-devel cmake ninja git sdl2 zenity vulkan-headers vulkan-icd-loader vulkan-tools nvidia-utils curl openssl nlohmann-json
./scripts/build.sh
```

## Launch a game

Install Steam and a Proton version through Steam, or install Wine. Run:

```bash
./build/hydralinux --launch-game
```

A file picker opens. Choose the game's main Windows `.exe`. HydraLinux tries Steam Proton first, then Wine. Install `kdialog` instead of `zenity` if preferred. You can set a Proton script explicitly:

```bash
HYDRALINUX_PROTON="/path/to/Proton - Experimental/proton" ./build/hydralinux --launch-game
```

The first launch may take time while the compatibility prefix is initialized. The default prefix is stored under `~/.local/share/hydralinux/` (or `$XDG_DATA_HOME/hydralinux`). Use only software and data you are authorized to run. HydraLinux does not bypass DRM, account checks, anti-cheat, encryption, or game licensing restrictions.

## Vulkan test and diagnostics

```bash
./build/hydralinux --window-test
./build/hydralinux --diagnostics
ctest --test-dir build --output-on-failure
```

## Performance architecture

HydraLinux can use upstream Proton/Wine, DXVK, VKD3D-Proton, Gamescope, and MangoHud. These remain separately installed and licensed. See [docs/PERFORMANCE_STACK.md](docs/PERFORMANCE_STACK.md) and [docs/BENCHMARKING.md](docs/BENCHMARKING.md).

## License

Apache-2.0. See [LICENSE](LICENSE).
