# HydraLinux

**Experimental Linux-native compatibility research and Vulkan runtime foundation for CachyOS/NVIDIA.**

HydraLinux is not currently a playable GTA port. This repository builds a legitimate Linux graphics/runtime test foundation and a metadata-only interface for user-selected, lawfully accessible data.

> No proprietary game executable, copyrighted assets, console decryption keys, DRM circumvention, or game-specific copyrighted code is included. This project does not decrypt Xbox dumps or claim to run GTA.

## Current implementation

- C++20 Linux runtime foundation.
- Vulkan loader/device discovery and NVIDIA vendor identification.
- GPU capability reporting and logical-device/graphics-queue smoke test.
- **Interactive Vulkan swapchain test:** creates an SDL2 window, selects a GPU with graphics + presentation support, creates a swapchain/render pass/framebuffers, submits frames, presents them, handles resize, and displays a live FPS estimate in the title bar.
- Safe asset-root inventory (relative filenames and byte sizes only).
- CMake/Ninja build, regression tests, and GitHub Actions build/test workflow.
- Read-only host gaming-stack checker and optional Gamescope/MangoHud launch wrapper.

The window test currently clears the swapchain to a smoothly changing color. It validates Vulkan device creation, presentation, frame submission, and resize handling; it is not yet a 3D renderer and does not load or run a game. CI runs a bounded 120-frame version on Mesa's software Vulkan driver under Xvfb and publishes a Linux x86_64 test executable artifact when all checks pass. Set `HYDRALINUX_TEST_FRAMES=120` to make the window test exit automatically after 120 presented frames (useful for automated smoke tests).

## Build on CachyOS

```bash
sudo pacman -Syu
sudo pacman -S --needed base-devel cmake ninja git sdl2 vulkan-headers vulkan-icd-loader vulkan-tools nvidia-utils
chmod +x scripts/build.sh
./scripts/build.sh
```

Run the interactive Vulkan test (requires a graphical desktop session and a working Vulkan driver). It presents a smoothly changing clear color, updates the window title with an FPS estimate, and supports resizing. Press the window close button to exit:

```bash
./build/hydralinux --window-test
```

Run GPU diagnostics:

```bash
./build/hydralinux --diagnostics
```

Check optional gaming components:

```bash
bash scripts/check-gaming-stack.sh
```

Inventory a user-selected data directory:

```bash
./build/hydralinux --scan-assets /path/to/your/lawfully-accessible-data
```

Run tests:

```bash
ctest --test-dir build --output-on-failure
```

## Performance architecture

HydraLinux will integrate established upstream components rather than reimplement their low-level work: Proton/Wine for the compatibility environment, DXVK for D3D9/10/11, VKD3D-Proton for D3D12, Gamescope for optional presentation/scaling, and MangoHud for repeatable measurements. These are optional, independently licensed dependencies; HydraLinux does not bundle or replace their binaries.

See [docs/PERFORMANCE_STACK.md](docs/PERFORMANCE_STACK.md) and [docs/BENCHMARKING.md](docs/BENCHMARKING.md).

## Roadmap

1. Platform layer: process, filesystem, threading, logging.
2. Graphics layer: validated Vulkan swapchain (current), then shader pipelines, vertex/index buffers, textures, and 3D scene rendering.
3. Asset interface: user-selected data roots and documented, lawful metadata interfaces.
4. Compatibility research: generic, documented interfaces that can be implemented lawfully.
5. Frontend: launcher/diagnostics once a supported runtime exists.

## NVIDIA notes

The GPU picker prefers discrete devices and adds a small NVIDIA preference, but this is only a heuristic. It does not promise DLSS, Reflex, ray tracing, frame generation, or game compatibility. Those require specific hardware, driver extensions, implementation, and validation.

## Contributing

Include GPU model, driver version, desktop environment, and exact build/run logs. Do not upload game dumps, keys, executables, or copyrighted assets.

## License

Apache-2.0. See [LICENSE](LICENSE).
