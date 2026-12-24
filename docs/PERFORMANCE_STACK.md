# HydraLinux performance and compatibility stack

HydraLinux integrates established upstream projects instead of maintaining private forks of complex graphics translation layers. Each dependency remains independently versioned and licensed.

## Runtime components

| Component | Responsibility | HydraLinux policy |
| --- | --- | --- |
| [Steam Proton](https://github.com/ValveSoftware/Proton) | Wine-based Windows game compatibility runtime | Prefer the Proton version installed and managed by Steam. |
| [DXVK](https://github.com/doitsujin/dxvk) | Direct3D 9/10/11 to Vulkan | Use the build paired with the selected Proton runtime. |
| [VKD3D-Proton](https://github.com/HansKristian-Work/vkd3d-proton) | Direct3D 12 to Vulkan | Use the build paired with Proton; verify Vulkan feature support. |
| [Gamescope](https://github.com/ValveSoftware/gamescope) | Compositor, resolution management, scaling, frame pacing | Optional; enable only after checking compositor and driver support. |
| [MangoHud](https://github.com/flightlessmango/MangoHud) | FPS, frametime, CPU/GPU utilization, temperatures and logging | Use for repeatable performance measurement. |
| [GOverlay](https://github.com/benjamimgois/goverlay) | GUI configuration for overlays | Optional. |
| [GameMode](https://github.com/FeralInteractive gamemode) | Per-game system performance optimization hooks | Optional; use distro-supported service/configuration. |

HydraLinux does not bundle these projects' binaries or copy their source. Proton normally supplies matched DXVK and VKD3D-Proton components; do not globally layer competing copies over that runtime.

## CachyOS setup

For Arch-based systems, run the interactive package bootstrap:

```bash
bash scripts/setup-gaming-stack.sh
```

It offers Steam, Wine/Winetricks fallback, Vulkan tools and loader (including 32-bit loader), Gamescope, MangoHud, GOverlay, GameMode, and a native file picker. It detects NVIDIA hardware and offers the corresponding NVIDIA userspace packages. It does not install or replace a kernel, force a driver change, or download a game.

Ensure the multilib repository is enabled before installing Steam and 32-bit packages. Keep the NVIDIA kernel module and userspace driver packages matched to the installed kernel. Reboot after driver updates when required by the distribution.

Steam should manage Proton. Install a current stable Proton release and, if desired, a separately maintained Proton build through a trusted supported manager. DXVK and VKD3D-Proton should stay paired with that Proton build.

Run read-only diagnostics:

```bash
bash scripts/check-gaming-stack.sh
```

## NVIDIA and display path

1. Confirm the active GPU, kernel driver, NVIDIA userspace driver, Vulkan loader, and Vulkan ICD all agree.
2. Confirm the 64-bit and 32-bit Vulkan loader/driver paths are installed when the target runtime needs both.
3. Check Vulkan device enumeration with `vulkaninfo --summary`; a present NVIDIA card alone does not prove Vulkan is working.
4. Keep Gamescope optional. Validate its current NVIDIA DRM modesetting and compositor requirements on the actual machine.
5. Use Gamescope FSR/NIS only when the selected mode and driver support it. Upscaling may reduce GPU work but cannot fix CPU bottlenecks or missing GPU features.

## Launch and performance measurement

HydraLinux's generic launcher selects an executable and tries a detected Steam Proton runtime, then Wine. This is a fallback path only. Games that depend on Steam app identity, launch arguments, a publisher launcher, online services, or anti-cheat must be started through their official supported platform; a raw executable launch may fail even when Proton is installed.

The existing `scripts/run-game.sh` can wrap a command with MangoHud and optionally Gamescope:

```bash
HYDRALINUX_MANGOHUD=1 HYDRALINUX_GAMESCOPE=1 \
  HYDRALINUX_FPS_LIMIT=60 HYDRALINUX_UPSCALER=fsr \
  bash scripts/run-game.sh <game-launch-command>
```

Measure average FPS, 1% lows, frametime consistency, CPU/GPU utilization, temperatures, and VRAM use. Compare the same scene, resolution, settings, driver, runtime, and benchmark duration. Report cold-cache and warm-cache runs separately. Never claim performance gains without repeatable measurements.

## Compatibility limits

A compatibility layer cannot manufacture unsupported GPU features, memory, CPU performance, or game-specific fixes. A successful Vulkan smoke test proves only that the test path can create and present a Vulkan swapchain; it does not prove Direct3D 12 translation or any commercial game's compatibility.

HydraLinux does not bypass DRM, account checks, anti-cheat, encryption, or licensing. Compatibility must be verified on the target hardware and through the game's supported distribution path.
