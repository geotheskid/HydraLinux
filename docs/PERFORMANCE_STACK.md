# HydraLinux performance and compatibility stack

HydraLinux should integrate established upstream projects instead of maintaining private forks of complex graphics translation layers. Each dependency remains independently versioned and licensed; this repository documents integration and provides diagnostics/orchestration only.

## Upstream components

| Component | Responsibility | Integration direction |
| --- | --- | --- |
| [Proton](https://github.com/ValveSoftware/Proton) | Wine-based Windows game compatibility bundle | Use an installed Proton runtime where a supported game workflow exists. |
| [DXVK](https://github.com/doitsujin/dxvk) | Direct3D 9/10/11 to Vulkan | Rely on the compatible DXVK build shipped by the selected Proton runtime; don't layer a second copy over it. |
| [VKD3D-Proton](https://github.com/HansKristian-Work/vkd3d-proton) | Direct3D 12 to Vulkan | Use the version paired with the selected Proton runtime. D3D12 requires a sufficiently capable Vulkan driver. |
| [Gamescope](https://github.com/ValveSoftware/gamescope) | Game-focused compositor, resolution management, scaling, frame pacing | Optional launch wrapper, only when supported by the host compositor and GPU driver. |
| [MangoHud](https://github.com/flightlessmango/MangoHud) | FPS, frametime, CPU/GPU utilization, temperatures and logging | Primary repeatable performance measurement overlay. |
| [GOverlay](https://github.com/benjamimgois/goverlay) | GUI configuration for MangoHud and related overlays | Optional user-facing configuration tool. |

HydraLinux does not bundle these projects' binaries or copy their source into this repository. Follow each upstream project's license and release notes.

## NVIDIA and display path

1. Query Vulkan physical devices and identify the NVIDIA vendor ID.
2. Prefer a discrete GPU with a graphics queue and adequate device-local memory; keep the score visible in diagnostics instead of hiding the selection heuristic.
3. Record the GPU model, driver, Vulkan loader/device API versions, display mode, and compositor before each benchmark.
4. Keep Gamescope optional. Its upstream documentation describes nested/embedded modes and NVIDIA proprietary-driver requirements; verify the current driver and DRM modesetting setup on the actual test machine.
5. Expose upscaling only when the active path supports it. Gamescope documents FSR and NVIDIA Image Scaling modes, but image quality and performance vary by GPU and game.

A higher internal render resolution is not automatically faster. Upscaling can trade image quality for lower GPU work, while a CPU-limited workload may see little or no FPS gain.

## Performance rules

- Measure before tuning. Capture average FPS, 1% lows, frametime consistency, GPU/CPU utilization, temperatures, and VRAM use.
- Use the same scene, resolution, quality settings, driver, runtime, and benchmark duration for comparisons.
- Warm shader/pipeline caches before the measured pass; report cold-cache and warm-cache results separately.
- Avoid forcing undocumented environment variables or global driver overrides. Keep per-game settings isolated and reversible.
- Don't claim a performance improvement unless repeated runs show it without unacceptable frame pacing or visual regressions.
- Do not force an FPS cap or disable synchronization globally. Prefer user-selected per-game limits and display-aware pacing.
- Keep a conservative compatibility path when a newer optional feature or extension is unsupported.

## CachyOS host packages

The host should provide a working NVIDIA driver/Vulkan ICD, Vulkan loader/tools, and the optional gaming components. Package names and availability can change, so confirm them against the enabled CachyOS repositories before installing. HydraLinux's build does not install or replace graphics drivers.

Typical optional tools include Gamescope, MangoHud, and GOverlay. Proton is normally supplied through the game platform's runtime manager. DXVK and VKD3D-Proton are generally selected as part of that compatibility runtime rather than installed as competing global overrides.

## Current implementation boundary

HydraLinux currently reports Vulkan device properties and ranks candidates for a future renderer. It does not yet create a rendering device, render frames, translate Direct3D, invoke Proton, or launch a commercial game. Those are separate milestones and require real hardware validation.
