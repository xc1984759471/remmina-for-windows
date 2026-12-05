#!/usr/bin/env bash
# Compile Remmina's bundled gettext .po files into .mo binaries.
# Translation resources are bundled in the source tree (po/) — no external
# download needed. Output layout: <out>/<lang>/LC_MESSAGES/remmina.mo
set -e

SRC_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${1:-$SRC_ROOT/packaging/stage/share/locale}"
MSGFMT="${MSGFMT:-/d/msys64/clang64/bin/msgfmt.exe}"

[ -x "$MSGFMT" ] || MSGFMT=msgfmt

mkdir -p "$OUT"
count=0
for po in "$SRC_ROOT"/po/*.po; do
  [ -f "$po" ] || continue
  lang="$(basename "$po" .po)"
  destdir="$OUT/$lang/LC_MESSAGES"
  mkdir -p "$destdir"
  if "$MSGFMT" -o "$destdir/remmina.mo" "$po" 2>/dev/null; then
    count=$((count + 1))
  fi
done
echo "[*] Compiled $count translations into $OUT"
