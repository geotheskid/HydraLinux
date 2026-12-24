# HydraLinux

**Experimental Linux gaming compatibility runtime and Vulkan diagnostics foundation for CachyOS/Arch-based systems.**

HydraLinux opens into a custom dark-violet desktop game center. Browse to a Windows .exe in your own game installation, save that selection, and launch it through detected Steam Proton or Wine. It also provides host gaming-stack setup/diagnostics, a Vulkan presentation test, and AppImage releases. It is not a native GTA port and does not guarantee compatibility with any particular commercial game.

> No proprietary game executable, copyrighted assets, DRM circumvention, console decryption keys, or game-specific copyrighted code is included. HydraLinux does not bypass licensing, account checks, or anti-cheat.

## Runtime support

- Generic `.exe` selection and launch through detected Steam Proton, with Wine as a fallback.
- CachyOS/Arch gaming-stack bootstrap: Steam, Wine/Winetricks, Vulkan tools and 32-bit Vulkan loader, Gamescope, MangoHud, GOverlay, GameMode, and a native file picker.
- Read-only runtime diagnostics for Steam, Vulkan, NVIDIA driver status, and optional performance tools.
- Proton manages its matched DXVK and VKD3D-Proton components; HydraLinux does not install competing global copies.
- Optional Gamescope/MangoHud wrapper for performance overlays, frame caps, and supported upscaling.
- C++20 Vulkan GPU diagnostics and interactive Vulkan swapchain smoke test.

## Install gaming prerequisites (CachyOS/Arch)

Make sure the multilib repository is enabled in `/etc/pacman.conf`, then run:

```bash
bash scripts/setup-gaming-stack.sh
```

Review the package list and confirm before installation. The script does not replace the kernel or force a GPU driver change. Keep NVIDIA kernel-module and userspace packages matched; reboot after driver updates when required by your distribution.

Open Steam, install a current Proton version through Steam's Compatibility settings, and enable Steam Play for supported titles. Proton supplies compatible DXVK/VKD3D-Proton versions as part of its runtime. Do not stack separate global copies on top.

Check the host:

```bash
bash scripts/check-gaming-stack.sh
```

## Launch

Build HydraLinux, then run:

```bash
./build/hydralinux --launch-game
```

The file picker accepts a Windows `.exe`. HydraLinux tries detected Steam Proton first, then Wine. You can explicitly select a Proton script:

```bash
HYDRALINUX_PROTON="/path/to/Proton - Experimental/proton" ./build/hydralinux --launch-game
```

The generic executable path may not provide a game's required Steam app identity, launcher arguments, publisher client, online services, or anti-cheat. When required, launch through the game's official supported platform instead of selecting the executable directly. No runtime can make unsupported GPU features, insufficient hardware, or game-specific incompatibilities disappear.

## Performance tools

```bash
HYDRALINUX_MANGOHUD=1 HYDRALINUX_GAMESCOPE=1 \
  HYDRALINUX_FPS_LIMIT=60 HYDRALINUX_UPSCALER=fsr \
  bash scripts/run-game.sh <game-launch-command>
```

Gamescope and upscaling are optional and hardware/compositor dependent. Measure FPS, 1% lows, frametimes, GPU/CPU utilization, temperatures, and VRAM before claiming a performance improvement. See [docs/PERFORMANCE_STACK.md](docs/PERFORMANCE_STACK.md) and [docs/BENCHMARKING.md](docs/BENCHMARKING.md).

## Build on CachyOS

```bash
sudo pacman -Syu
sudo pacman -S --needed base-devel cmake ninja git sdl2 sdl2_ttf ttf-dejavu zenity pkgconf vulkan-headers vulkan-icd-loader vulkan-tools curl openssl nlohmann-json
./scripts/build.sh
```

## AppImage and updates

Every successful push build publishes a uniquely versioned GitHub Release with the x86_64 AppImage and SHA-256 checksum. The AppImage updater checks the latest release and verifies the downloaded checksum before replacing the installed AppImage. Updates require internet access and write permission to the AppImage's folder; restart after an update.

See [docs/APPIMAGE_UPDATES.md](docs/APPIMAGE_UPDATES.md).

## Tests

```bash
./build/hydralinux --window-test
./build/hydralinux --diagnostics
ctest --test-dir build --output-on-failure
```

## License

Apache-2.0. See [LICENSE](LICENSE).
