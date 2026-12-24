# HydraLinux

**Experimental Linux-native compatibility research for CachyOS and NVIDIA GPUs.**

HydraLinux is a research framework, not a playable GTA port. Its first milestone is a reproducible Linux/Vulkan runtime foundation, GPU diagnostics, and a manifest-oriented interface for user-selected, lawfully accessible game data.

> No proprietary game executable, copyrighted assets, console decryption keys, DRM circumvention, or game-specific copyrighted code is included. This repository does not claim to decrypt Xbox dumps or run GTA.

## Current scope

- C++20 Linux runtime foundation.
- Vulkan loader/device discovery and NVIDIA vendor identification.
- GPU diagnostics for device name, vendor/device IDs, API version, and driver version.
- Safe asset-root inventory (relative filenames and byte sizes only).
- CMake/Ninja build and automated GitHub Actions build/test workflow.
- Regression tests for filesystem inventory behavior.

## Status

Early scaffold. This is not yet a game runtime, emulator, renderer, or GTA port. A successful build only verifies this foundation compiles and its current tests pass; it does not establish compatibility with any commercial game.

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

Inventory a user-selected data directory:

```bash
./build/hydralinux --scan-assets /path/to/your/lawfully-accessible-data
```

Run tests:

```bash
ctest --test-dir build --output-on-failure
```

The scanner reports filenames, sizes, and aggregate counts only. It does not parse, decrypt, modify, or execute proprietary package formats.

## Architecture roadmap

1. **Platform layer** — Linux process, filesystem, threading, and logging.
2. **Graphics layer** — Vulkan instance/device selection, capability reporting, and later a minimal renderer.
3. **Asset interface** — user-selected data roots and documented, lawful metadata interfaces.
4. **Compatibility research** — generic, documented interfaces and formats that can be implemented lawfully.
5. **Frontend** — diagnostics and eventually a launcher once a supported runtime exists.

## NVIDIA notes

HydraLinux identifies Vulkan physical devices with NVIDIA's PCI vendor ID (`0x10DE`). It does not hard-code a GPU model or promise DLSS, Reflex, ray tracing, or game compatibility. Those depend on hardware, driver support, extensions, and a functioning renderer.

## Contributing

Include hardware/driver details, exact build logs, and reproducible test steps with bug reports. Do not upload game dumps, keys, executables, or copyrighted assets.

## License

Apache-2.0. See [LICENSE](LICENSE).
