# HydraLinux

**Experimental Linux-native compatibility research for CachyOS and NVIDIA GPUs.**

HydraLinux is a research framework, not a playable GTA port. Its current milestone is a reproducible Linux/Vulkan runtime foundation, GPU diagnostics, and a manifest-oriented interface for user-selected, lawfully accessible game data.

> No proprietary game executable, copyrighted assets, console decryption keys, DRM circumvention, or game-specific copyrighted code is included. This repository does not claim to decrypt Xbox dumps or run GTA.

## Current implementation

- C++20 Linux runtime foundation.
- Vulkan loader/device discovery and NVIDIA vendor identification.
- GPU capability reporting: device class, graphics queue, device-local memory, Vulkan API, driver version, and maximum 2D image dimension.
- Transparent GPU candidate ranking and a logical-device/graphics-queue smoke test.
- Safe asset-root inventory (relative filenames and byte sizes only).
- CMake/Ninja build, regression tests, and GitHub Actions build/test workflow.
- Read-only host gaming-stack checker and optional Gamescope/MangoHud launch wrapper.

## Status

Early scaffold. This is not yet a game runtime, emulator, renderer, or GTA port. A successful build verifies only that this foundation compiles and its current tests pass; it does not establish compatibility with any commercial game.

## Build on CachyOS

```bash
sudo pacman -Syu
sudo pacman -S --needed base-devel cmake ninja git vulkan-headers vulkan-icd-loader vulkan-tools nvidia-utils
chmod +x scripts/build.sh
./scripts/build.sh
```

Run diagnostics:

```bash
./build/hydralinux --diagnostics
```

Check optional gaming components (read-only):

```bash
bash scripts/check-gaming-stack.sh
```

Optional test-program launch with MangoHud:

```bash
bash scripts/run-game.sh /path/to/your/test-program
```

Optional Gamescope + MangoHud (when Gamescope and mangoapp are installed):

```bash
HYDRALINUX_GAMESCOPE=1 bash scripts/run-game.sh /path/to/your/test-program
```

Inventory a user-selected data directory:

```bash
./build/hydralinux --scan-assets /path/to/your/lawfully-accessible-data
```

Run tests:

```bash
ctest --test-dir build --output-on-failure
```

The scanner reports filenames, sizes, and aggregate counts only. It does not parse, decrypt, modify, or execute proprietary package formats.

## Performance architecture

HydraLinux will integrate established upstream components instead of reimplementing their low-level work: Proton/Wine for the compatibility environment, DXVK for D3D9/10/11, VKD3D-Proton for D3D12, Gamescope for optional presentation/scaling, and MangoHud for repeatable performance measurements. These are optional, independently licensed dependencies; HydraLinux does not bundle or replace their binaries.

See [docs/PERFORMANCE_STACK.md](docs/PERFORMANCE_STACK.md) for the component roles and NVIDIA considerations, and [docs/BENCHMARKING.md](docs/BENCHMARKING.md) for repeatable FPS/frametime testing.

## Roadmap

1. **Platform layer** — Linux process, filesystem, threading, and logging.
2. **Graphics layer** — Vulkan instance/device selection, capability reporting, then a minimal renderer and presentation path.
3. **Asset interface** — user-selected data roots and documented, lawful metadata interfaces.
4. **Compatibility research** — generic, documented interfaces and formats that can be implemented lawfully.
5. **Frontend** — diagnostics and eventually a launcher once a supported runtime exists.

## NVIDIA notes

HydraLinux identifies NVIDIA devices using PCI vendor ID `0x10DE`. The current ranking is a visible heuristic, not a final device-selection contract. It does not promise DLSS, Reflex, ray tracing, frame generation, or game compatibility. Those require a working renderer, supported hardware, driver extensions, and validation on the target system.

## Contributing

Include hardware/driver details, exact build logs, and reproducible test steps with bug reports. Do not upload game dumps, keys, executables, or copyrighted assets.

## License

Apache-2.0. See [LICENSE](LICENSE).
