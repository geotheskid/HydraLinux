# HydraLinux

**Experimental Linux-native compatibility research for CachyOS and NVIDIA GPUs.**

HydraLinux is a research framework, not a playable GTA port. Its first milestone is a reproducible Linux/Vulkan runtime foundation, GPU diagnostics, and a manifest-based interface for user-supplied, lawfully accessible game data.

> No proprietary game executable, copyrighted assets, console decryption keys, DRM circumvention, or game-specific copyrighted code is included. This repository does not claim to decrypt Xbox dumps or run GTA.

## Current scope

- C++20 Linux runtime foundation.
- Vulkan loader/device discovery, with NVIDIA device preference.
- Diagnostics for driver, device, API version, and capabilities.
- CachyOS/Arch build and dependency scripts.
- Safe asset-root scanner that inventories files without attempting to decrypt, modify, or execute them.

## Status

Early scaffold. This is not yet a game runtime, emulator, renderer, or GTA port.

## Build on CachyOS

```bash
sudo pacman -Syu
sudo pacman -S --needed base-devel cmake ninja git vulkan-headers vulkan-icd-loader vulkan-tools nvidia-utils
chmod +x scripts/build.sh
./scripts/build.sh
```

Run:

```bash
./build/hydralinux --diagnostics
./build/hydralinux --scan-assets /path/to/your/lawfully-accessible-data
```

The scanner reports filenames, sizes, and aggregate counts only. It does not parse proprietary package formats.

## Architecture (planned)

1. **Platform layer** — Linux process, filesystem, threading, logging.
2. **Graphics layer** — Vulkan instance/device selection and capability reporting.
3. **Asset interface** — user-selected data roots and a documented inventory API.
4. **Compatibility research** — generic, documented interfaces and formats that can be implemented lawfully.
5. **Frontend** — diagnostics and eventually a launcher once a supported runtime exists.

## NVIDIA notes

HydraLinux prefers a Vulkan physical device whose vendor ID is NVIDIA (0x10DE), but it does not hard-code a GPU model or promise DLSS/Reflex support. Those require supported hardware, driver extensions, and a functioning renderer.

## Contributing

Include hardware/driver details, exact build logs, and reproducible test steps with bug reports. Do not upload game dumps, keys, executables, or copyrighted assets.

## License

Apache-2.0. See [LICENSE](LICENSE).
