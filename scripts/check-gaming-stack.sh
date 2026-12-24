#!/usr/bin/env bash
set -u

check_tool() {
  local label="$1" command_name="$2"
  if command -v "$command_name" >/dev/null 2>&1; then
    printf '[found] %-16s %s\n' "$label" "$(command -v "$command_name")"
  else
    printf '[missing] %-14s %s\n' "$label" "$command_name"
  fi
}

echo "HydraLinux gaming runtime diagnostics"
echo "Read-only: this script does not install packages or change driver settings."
echo
check_tool "Steam" steam
check_tool "Vulkan loader" vulkaninfo
check_tool "Wine fallback" wine
check_tool "Gamescope" gamescope
check_tool "MangoHud" mangohud
check_tool "GOverlay" goverlay
check_tool "Zenity picker" zenity
check_tool "KDialog picker" kdialog

echo
if command -v vulkaninfo >/dev/null 2>&1; then
  echo "Vulkan summary:"
  vulkaninfo --summary 2>&1 | sed -n '1,100p' || echo "Vulkan query failed."
else
  echo "Vulkan tools missing; install vulkan-tools and verify the GPU's Vulkan ICD."
fi

echo
if command -v nvidia-smi >/dev/null 2>&1; then
  echo "NVIDIA driver:"
  nvidia-smi --query-gpu=name,driver_version,memory.total --format=csv,noheader 2>&1 || true
else
  echo "NVIDIA tooling not detected (normal for non-NVIDIA systems)."
fi

echo
if command -v ldconfig >/dev/null 2>&1; then
  if ldconfig -p 2>/dev/null | grep -Eq 'libvulkan\.so\.1.*(i386|x86-32)'; then
    echo "[found] 32-bit Vulkan loader appears in the linker cache."
  else
    echo "[check] 32-bit Vulkan loader not confirmed by ldconfig."
  fi
fi

echo
echo "Steam manages Proton and its paired DXVK/VKD3D-Proton versions."
echo "Install a current Proton version in Steam, enable Steam Play for supported titles,"
echo "and launch through the official game platform when it is required."
echo "See docs/PERFORMANCE_STACK.md. This report cannot certify any particular game."
