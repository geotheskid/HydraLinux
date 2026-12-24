#!/usr/bin/env bash
set -euo pipefail

if [[ $# -eq 0 ]]; then
  echo "Usage: bash scripts/run-game.sh <program> [args...]" >&2
  echo "Optional: HYDRALINUX_GAMESCOPE=1 HYDRALINUX_MANGOHUD=1" >&2
  echo "Optional Gamescope: HYDRALINUX_FPS_LIMIT=60 HYDRALINUX_UPSCALER=fsr|nis" >&2
  exit 2
fi

mangohud_enabled="${HYDRALINUX_MANGOHUD:-1}"
gamescope_enabled="${HYDRALINUX_GAMESCOPE:-0}"
fps_limit="${HYDRALINUX_FPS_LIMIT:-}"
upscaler="${HYDRALINUX_UPSCALER:-}"

if [[ "$mangohud_enabled" != "0" && "$mangohud_enabled" != "1" ]]; then
  echo "HYDRALINUX_MANGOHUD must be 0 or 1." >&2
  exit 2
fi
if [[ "$gamescope_enabled" != "0" && "$gamescope_enabled" != "1" ]]; then
  echo "HYDRALINUX_GAMESCOPE must be 0 or 1." >&2
  exit 2
fi
if [[ -n "$fps_limit" && ! "$fps_limit" =~ ^[1-9][0-9]{0,3}$ ]]; then
  echo "HYDRALINUX_FPS_LIMIT must be a positive integer." >&2
  exit 2
fi
if [[ -n "$upscaler" && "$upscaler" != "fsr" && "$upscaler" != "nis" ]]; then
  echo "HYDRALINUX_UPSCALER must be fsr or nis." >&2
  exit 2
fi

if [[ "$gamescope_enabled" == "1" ]]; then
  if ! command -v gamescope >/dev/null 2>&1; then
    echo "Gamescope was requested but is not installed." >&2
    exit 127
  fi

  args=()
  [[ -n "$fps_limit" ]] && args+=(-r "$fps_limit")
  [[ -n "$upscaler" ]] && args+=(-F "$upscaler")

  if [[ "$mangohud_enabled" == "1" ]]; then
    if command -v mangoapp >/dev/null 2>&1; then
      exec gamescope "${args[@]}" --mangoapp -- "$@"
    fi
    echo "mangoapp not found; launching Gamescope without its MangoHud overlay." >&2
  fi
  exec gamescope "${args[@]}" -- "$@"
fi

if [[ "$mangohud_enabled" == "1" ]] && command -v mangohud >/dev/null 2>&1; then
  exec mangohud "$@"
fi

exec "$@"
