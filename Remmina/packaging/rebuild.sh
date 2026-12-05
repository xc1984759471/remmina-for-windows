#!/usr/bin/env bash
# rebuild.sh - one-command rebuild for the Windows port.
#
# 1. Silently uninstalls previously installed Remmina builds (the /D= install
#    at D: automatically; a C: Program Files install only when elevated).
# 2. Reconfigures + rebuilds with MSYS2 clang64.
# 3. Re-stages runtime dependencies and regenerates the single NSIS installer
#    (default C:\Program Files\Remmina).
# 4. Installs to D: with the /D= parameter so the test copy is ready to run.
#
# Usage:  bash packaging/rebuild.sh
#         bash packaging/rebuild.sh --no-install   (skip step 4)
set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

CLANG64_BIN=${CLANG64_BIN:-/d/msys64/clang64/bin}
CLANG64_ROOT=${CLANG64_ROOT:-$(dirname "$CLANG64_BIN")}
PY="${PYTHON:-$CLANG64_BIN/python.exe}"
CMAKE="$CLANG64_BIN/cmake.exe"
NINJA="$CLANG64_BIN/ninja.exe"
MAKENSIS="$CLANG64_BIN/makensis.exe"
export PATH="$CLANG64_BIN:$PATH"
# VTE 0.68 was built from source (MSYS2 clang64 ships no GTK VTE package).
# Expose its pkg-config metadata so CMake's FindVTE locates headers + library.
VTE_ROOT=${VTE_ROOT:-$(cd "$ROOT/.." && pwd)/vte-install}
export PKG_CONFIG_PATH="$VTE_ROOT/lib/pkgconfig:${PKG_CONFIG_PATH:-}"

echo "=== [0/4] stop running Remmina instances (avoid stale in-memory code) ==="
powershell.exe -NoProfile -Command "Get-Process remmina -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Milliseconds 500" >/dev/null 2>&1 || true

echo "=== [1/4] uninstall installed builds ==="
"$PY" packaging/uninstall_installed.py

echo "=== [2/4] rebuild ==="
# VTE 0.68 was built from source (vte-install) and installed into clang64;
# keep these options explicit so a fresh cache still enables the interactive
# SSH terminal and the FreeRDP3-based RDP plugin.
"$CMAKE" -S "$ROOT" -B "$ROOT/build-win" \
  -DWITH_VTE=ON -DHAVE_LIBAPPINDICATOR=OFF -DWITH_FREERDP3=ON \
  -DWinPR_DIR="$CLANG64_ROOT/lib/cmake/WinPR3" \
  -DFreeRDP_DIR="$CLANG64_ROOT/lib/cmake/FreeRDP3" \
  -DFreeRDP-Client_DIR="$CLANG64_ROOT/lib/cmake/FreeRDP-Client3"
"$NINJA" -C "$ROOT/build-win" -j4

echo "=== [3/4] stage + package ==="
bash packaging/deploy_stage.sh
"$MAKENSIS" packaging/remmina.nsi

if [ "$1" = "--no-install" ]; then
  echo "=== [4/4] skipped (--no-install) ==="
  exit 0
fi

echo "=== [4/4] install to D: via /D= parameter ==="
"$PY" packaging/install_d.py
