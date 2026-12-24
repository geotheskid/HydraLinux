#!/usr/bin/env bash
set -u

check_tool() {
  local label="$1"
  local command_name="$2"
  if command -v "$command_name" >/dev/null 2>&1; then
    printf '[found] %-14s %s\n' "$label" "$(command -v "$command_name")"
  else
    printf '[missing] %-12s %s\n' "$label" "$command_name"
  fi
}

printf 'HydraLinux optional gaming-stack check\n'
printf 'This script only checks PATH; it does not install, change, or tune your system.\n\n'
check_tool 'Vulkan' vulkaninfo
check_tool 'Gamescope' gamescope
check_tool 'MangoHud' mangohud
check_tool 'GOverlay' goverlay
check_tool 'Steam' steam
check_tool 'Protontricks' protontricks

if command -v nvidia-smi >/dev/null 2>&1; then
  printf '\nNVIDIA driver status:\n'
  nvidia-smi --query-gpu=name,driver_version,memory.total --format=csv,noheader 2>/dev/null || \
    printf 'nvidia-smi exists, but the driver query failed.\n'
else
  printf '\nNVIDIA tooling not found (this may be expected on a non-NVIDIA system).\n'
fi

printf '\nFor supported configurations and caveats, see docs/PERFORMANCE_STACK.md.\n'
