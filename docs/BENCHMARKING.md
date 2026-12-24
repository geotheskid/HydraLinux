# Repeatable performance testing

Use the same scene, resolution, quality settings, display refresh rate, driver, and runtime for every comparison.

## Launch wrapper

The helper is opt-in and does not install packages or change system settings:

```bash
bash scripts/run-game.sh /path/to/your/test-program
```

Optional Gamescope + MangoHud:

```bash
HYDRALINUX_GAMESCOPE=1 HYDRALINUX_MANGOHUD=1 \
  bash scripts/run-game.sh /path/to/your/test-program
```

Optional Gamescope frame cap or scaler:

```bash
HYDRALINUX_GAMESCOPE=1 HYDRALINUX_FPS_LIMIT=60 HYDRALINUX_UPSCALER=fsr \
  bash scripts/run-game.sh /path/to/your/test-program
```

Set `HYDRALINUX_UPSCALER=nis` to request NVIDIA Image Scaling instead. These options are only passed to Gamescope when enabled; support depends on the installed Gamescope build and graphics driver. Leave them unset for the native baseline.

## Capture protocol

1. Record CPU, GPU, RAM, OS/kernel, driver, Vulkan version, display resolution/refresh rate, and runtime versions.
2. Record a baseline without Gamescope or upscaling.
3. Run the same reproducible scene at least three times. Keep cold-cache and warm-cache passes separate.
4. Capture average FPS, 1% lows, frametime graph, GPU load, CPU load, VRAM, and temperatures with MangoHud.
5. Change one variable at a time (resolution, scaler, runtime, or cap).
6. Compare medians and frametime consistency, not a single peak-FPS reading.
7. Reject changes that raise average FPS but create worse stutter, crashes, overheating, or major visual regressions.

## Result template

| Field | Value |
| --- | --- |
| Commit | |
| CPU / GPU | |
| Driver / Vulkan | |
| Runtime / translation layer | |
| Resolution / quality | |
| Scene and duration | |
| Cold-cache average / 1% low | |
| Warm-cache average / 1% low | |
| Median frametime / p99 frametime | |
| GPU utilization / VRAM | |
| Notes / regressions | |

Do not compare results from different scenes or settings as if they were controlled benchmarks. There is no universal "maximum FPS" switch: the bottleneck may be CPU, GPU, memory bandwidth, shader compilation, or frame pacing.
