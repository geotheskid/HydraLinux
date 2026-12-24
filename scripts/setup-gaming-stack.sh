#!/usr/bin/env bash
set -euo pipefail

# Installs the host-side Linux gaming prerequisites on Arch-based systems.
# Proton, DXVK, and VKD3D-Proton are managed as a matched Steam runtime.
if ! command -v pacman >/dev/null 2>&1; then
  echo "This installer currently supports Arch-based systems (including CachyOS)." >&2
  echo "On other distributions, install the equivalent packages manually; see docs/PERFORMANCE_STACK.md." >&2
  exit 2
fi

if [[ "${EUID}" -eq 0 ]]; then
  echo "Run this script as your normal user; it will request sudo when needed." >&2
  exit 2
fi

packages=(
  steam
  wine
  winetricks
  vulkan-tools
  vulkan-icd-loader
  lib32-vulkan-icd-loader
  gamescope
  mangohud
  goverlay
  gamemode
  lib32-gamemode
  zenity
)

# Add the matching 32-bit NVIDIA userspace only when an NVIDIA GPU is present.
if command -v lspci >/dev/null 2>&1 && lspci | grep -Eqi 'VGA|3D|Display' && lspci | grep -Eqi 'NVIDIA'; then
  packages+=(nvidia-utils lib32-nvidia-utils)
fi

echo "HydraLinux gaming runtime prerequisites:"
printf '  - %s\n' "${packages[@]}"
echo
echo "This installs distro packages only. It does not replace your kernel or GPU driver."
echo "Steam manages Proton and its paired DXVK/VKD3D-Proton components."
read -r -p "Install these packages with pacman? [y/N] " answer
case "$answer" in
  y|Y|yes|YES) ;;
  *) echo "Cancelled; no packages were installed."; exit 0 ;;
esac

sudo pacman -Syu --needed "${packages[@]}"

echo
echo "Install/enable a Proton version from Steam > Settings > Compatibility."
echo "For NVIDIA, reboot if the driver stack was updated, then run:"
echo "  bash scripts/check-gaming-stack.sh"
