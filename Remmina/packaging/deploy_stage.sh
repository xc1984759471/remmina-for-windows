#!/usr/bin/env bash
# deploy_stage.sh - collect Remmina Windows build + all runtime dependencies
# into a staging tree ready for NSIS.
#
# Layout is relative to the executable directory: on Windows main() makes the
# install root the current directory and all REMMINA_RUNTIME_* paths are
# relative to it, so $INSTDIR can be on C:, D: or any other drive.
#   bin/remmina.exe + bin/*.dll          -> $INSTDIR/
#   lib/remmina/plugins/*.dll            -> $INSTDIR/lib/remmina/plugins/
#   share/locale/<lang>/LC_MESSAGES/...  -> $INSTDIR/share/locale/...
#   share/icons/...                       -> $INSTDIR/share/icons/...
#   share/glib-2.0/schemas, etc/gtk-3.0  -> $INSTDIR/...
#
# Run from MSYS2 clang64 shell (or with clang64/bin on PATH).
# Usage:  bash packaging/deploy_stage.sh [STAGE_DIR]

set -e

CLANG64_BIN=${CLANG64_BIN:-/d/msys64/clang64/bin}
CLANG64_ROOT=${CLANG64_ROOT:-/d/msys64/clang64}
SRC_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$SRC_ROOT/build-win"
STAGE="${1:-$SRC_ROOT/packaging/stage}"
VTE_ROOT=${VTE_ROOT:-$(cd "$SRC_ROOT/.." && pwd)/vte-install}

OBJDUMP="$CLANG64_BIN/objdump.exe"
PY="${PYTHON:-$CLANG64_BIN/python.exe}"
[ -x "$PY" ] || PY=python3
export PATH="$CLANG64_BIN:$PATH"

echo "[*] STAGE = $STAGE"
# NOTE: do not wipe the tree. The host's safe-delete policy blocks bulk
# deletion of the large staging directory. All files below are overwritten in
# place; stale files from a previous stage are harmless (NSIS copies the whole
# tree and Windows DLL resolution prefers the exact filenames we ship).
mkdir -p "$STAGE/bin" "$STAGE/lib/remmina/plugins"

# ---- 1. Copy primary binaries ------------------------------------------------
# Plugin DLLs go into lib/remmina/plugins (the compiled-in plugin dir). The exe
# also resolves plugins relative to itself as a fallback (see patch in
# remmina_plugin_manager.c), so it works even if the user relocates the folder.
cp -v "$BUILD/src/remmina.exe"                          "$STAGE/bin/"
cp -v "$BUILD/plugins/rdp/remmina-plugin-rdp.dll"       "$STAGE/lib/remmina/plugins/"
cp -v "$BUILD/plugins/vnc/remmina-plugin-vnc.dll"       "$STAGE/lib/remmina/plugins/"
cp -v "$BUILD/plugins/spice/remmina-plugin-spice.dll"   "$STAGE/lib/remmina/plugins/"
cp -v "$BUILD/plugins/secret/remmina-plugin-secret.dll" "$STAGE/lib/remmina/plugins/"

# VTE 0.68 (built from source; no GTK VTE package in clang64) is linked into
# the core exe. Bundle its DLL alongside remmina.exe.
if [ -f "$VTE_ROOT/bin/libvte-2.91-0.dll" ]; then
  cp -v "$VTE_ROOT/bin/libvte-2.91-0.dll" "$STAGE/bin/"
fi

# ---- 2. Dependency closure ---------------------------------------------------
# Recursively resolve every lib*.dll imported by our binaries and copy it from
# clang64/bin into stage/bin. Done in Python to get a true transitive closure:
# a bash pipe subshell cannot update a shared associative array.
PY="${PYTHON:-$CLANG64_BIN/python.exe}"
[ -x "$PY" ] || PY=python3
# openssl3/ holds the OpenSSL 3 libcrypto/libssl pair required by libssh,
# libcurl, ngtcp2 and spice. clang64 ships OpenSSL 4 (-4) only, so without this
# fallback those DLLs get skipped as "system" libs and the bundle breaks on any
# clean machine. Kept in the source tree so dependency collection is reproducible.
OPENSSL3_DIR="$(dirname "$0")/openssl3"
"$PY" "$(dirname "$0")/collect_deps.py" \
  --dir "$OPENSSL3_DIR" \
  "$STAGE/bin" "$CLANG64_BIN" \
  "$STAGE/bin/remmina.exe" \
  "$STAGE/lib/remmina/plugins/remmina-plugin-rdp.dll" \
  "$STAGE/lib/remmina/plugins/remmina-plugin-vnc.dll" \
  "$STAGE/lib/remmina/plugins/remmina-plugin-spice.dll" \
  "$STAGE/lib/remmina/plugins/remmina-plugin-secret.dll"

# ---- 3. GDK-pixbuf loaders ---------------------------------------------------
mkdir -p "$STAGE/lib/gdk-pixbuf-2.0/2.10.0/loaders"
cp -v "$CLANG64_ROOT/lib/gdk-pixbuf-2.0/2.10.0/loaders/"*.dll \
      "$STAGE/lib/gdk-pixbuf-2.0/2.10.0/loaders/" 2>/dev/null || true
if [ -x "$CLANG64_BIN/gdk-pixbuf-query-loaders.exe" ]; then
  (cd "$STAGE" && "$CLANG64_BIN/gdk-pixbuf-query-loaders.exe" \
      lib/gdk-pixbuf-2.0/2.10.0/loaders/*.dll > lib/gdk-pixbuf-2.0/2.10.0/loaders.cache) \
    2>/dev/null || true
  # gdk-pixbuf-query-loaders canonicalises DLL paths to ABSOLUTE paths, so the
  # generated cache only works on the build machine. Rewrite them relative to
  # the install root (main() chdir's to the exe dir) so the installer is
  # relocatable. Without this, GTK cannot load image loaders after install and
  # remmina.exe aborts at startup with 0xc0000409 in ucrtbase.dll.
  "$PY" "$(dirname "$0")/fix_loaders_cache.py" \
      "$STAGE/lib/gdk-pixbuf-2.0/2.10.0/loaders.cache"
fi

# ---- 4. GTK settings + GLib schemas -----------------------------------------
mkdir -p "$STAGE/etc/gtk-3.0" "$STAGE/share/glib-2.0/schemas"
cp -v "$CLANG64_ROOT/etc/gtk-3.0/"* "$STAGE/etc/gtk-3.0/" 2>/dev/null || true
# Pin the GTK icon/widget theme. GTK on Windows does not discover themes from
# XDG dirs; remmina.c sets GTK_DATA_PREFIX to the exe dir so this file (and
# share/icons) are read relative to the portable install. Without it toolbar
# icons render as grey placeholders.
cat > "$STAGE/etc/gtk-3.0/settings.ini" <<'EOF'
[Settings]
gtk-icon-theme-name=Adwaita
gtk-theme-name=Adwaita
gtk-fallback-icon-theme=hicolor
EOF
cp -v "$CLANG64_ROOT/share/glib-2.0/schemas/"*.gschema.xml \
      "$STAGE/share/glib-2.0/schemas/" 2>/dev/null || true
if [ -x "$CLANG64_BIN/glib-compile-schemas.exe" ]; then
  "$CLANG64_BIN/glib-compile-schemas.exe" "$STAGE/share/glib-2.0/schemas" 2>/dev/null || true
fi

# ---- 5. Icons (Adwaita + AdwaitaLegacy + hicolor) ----------------------------
# adwaita-icon-theme 51 moved most full-colour UI icons (list-add,
# document-open, edit-find, go-previous/next, preferences-system, ...) into the
# separate adwaita-icon-theme-legacy package. Adwaita/index.theme declares
# "Inherits=AdwaitaLegacy,hicolor": without that directory the inheritance
# chain is broken and GTK renders blank/generic icons all over the UI.
for theme in Adwaita AdwaitaLegacy hicolor; do
  if [ -d "$CLANG64_ROOT/share/icons/$theme" ]; then
    mkdir -p "$STAGE/share/icons/$theme"
    # Copy CONTENTS (note the trailing "/."): "cp -r SRC DEST/" nests SRC into
    # DEST/SRC when DEST/SRC already exists, which once produced an empty
    # Adwaita/ tree with no index.theme at its root. GTK then could not resolve
    # the Inherits=AdwaitaLegacy,hicolor chain and rendered grey placeholder
    # icons all over the toolbar. Copying SRC/. avoids nesting entirely.
    cp -r "$CLANG64_ROOT/share/icons/$theme/." "$STAGE/share/icons/$theme/" || {
      echo "ERROR: failed to copy icon theme $theme" >&2; exit 1
    }
    cnt=$(find "$STAGE/share/icons/$theme" -type f | wc -l)
    echo "  icon theme $theme: $cnt files"
    [ "$cnt" -gt 0 ] || { echo "ERROR: icon theme $theme is empty" >&2; exit 1; }
  else
    echo "ERROR: source icon theme $theme missing at $CLANG64_ROOT/share/icons/$theme" >&2
    exit 1
  fi
done

# ---- 6. Remmina app icon into hicolor theme (fixes window/taskbar icon) ------
# gtk_window_set_default_icon_name("org.remmina.Remmina") looks the icon up by
# name in the icon theme; without these files Windows shows a generic icon.
for size in 16 22 24 32 48 64 128 256; do
  src="$SRC_ROOT/data/desktop/${size}x${size}/apps/org.remmina.Remmina.png"
  if [ -f "$src" ]; then
    destdir="$STAGE/share/icons/hicolor/${size}x${size}/apps"
    mkdir -p "$destdir"
    cp -v "$src" "$destdir/org.remmina.Remmina.png"
  fi
done
# NOTE: theme caches are regenerated at the very END of this script, after all
# Remmina custom emblems/actions/app icons have been copied. Generating the
# cache here (before 7b/7c) produces a hicolor cache that does not list the
# protocol/toolbar icons, which is a common cause of blank left-sidebar icons.

# ---- 7. Remmina's own data (from the build) ----------------------------------
if [ -d "$BUILD/data" ]; then
  mkdir -p "$STAGE/share/remmina"
  find "$BUILD/data" -type f \( -name '*.png' -o -name '*.svg' -o -name '*.xml' \) \
    -exec cp -v {} "$STAGE/share/remmina/" \; 2>/dev/null || true
fi

# ---- 7b. Protocol emblems (RDP/SSH/SFTP/VNC/SPICE icons in protocol list) ----
# GTK looks these up by icon name in the hicolor theme. Without them the
# protocol drop-down AND the connection window's left-side menu show a blank /
# generic icon. The core emblems (ssh, sftp, status-*) live in data/icons, but
# the RDP/VNC/SPICE (and their -ssh variants) emblems live inside the plugin
# source directories. Both sets must be installed into hicolor/scalable/emblems.
mkdir -p "$STAGE/share/icons/hicolor/scalable/emblems"
cp -v "$SRC_ROOT"/data/icons/scalable/emblems/org.remmina.Remmina-*.svg \
      "$STAGE/share/icons/hicolor/scalable/emblems/" 2>/dev/null || true
# Protocol emblems shipped inside plugin directories. Copy every plugin's
# scalable/emblems SVG so icons for RDP, VNC, SPICE (and tool/www variants)
# resolve by name at runtime.
for emblem in \
  "$SRC_ROOT"/plugins/rdp/scalable/emblems/org.remmina.Remmina-*.svg \
  "$SRC_ROOT"/plugins/vnc/scalable/emblems/org.remmina.Remmina-*.svg \
  "$SRC_ROOT"/plugins/spice/scalable/emblems/org.remmina.Remmina-*.svg \
  "$SRC_ROOT"/plugins/exec/scalable/emblems/org.remmina.Remmina-*.svg \
  "$SRC_ROOT"/plugins/www/scalable/emblems/org.remmina.Remmina-*.svg \
  "$SRC_ROOT"/plugins/gvnc/scalable/emblems/org.remmina.Remmina-*.svg; do
  [ -f "$emblem" ] && cp -v "$emblem" "$STAGE/share/icons/hicolor/scalable/emblems/" 2>/dev/null || true
done

# ---- 7c. Remmina custom toolbar/action icons -------------------------------
# rcw.c references org.remmina.Remmina-*-symbolic icons from the "actions"
# category (pin, go-home, fit-window, fullscreen, keyboard, scale, ...). These
# were previously missing, so the connection window's toolbars/sidebar showed
# broken-image placeholders. Install them into hicolor/scalable/actions.
mkdir -p "$STAGE/share/icons/hicolor/scalable/actions"
cp -v "$SRC_ROOT"/data/icons/scalable/actions/org.remmina.Remmina-*.svg \
      "$STAGE/share/icons/hicolor/scalable/actions/" 2>/dev/null || true

# ---- 7d. App "symbolic" icon used by the left-side menu header -------------
# data/desktop/scalable/apps holds org.remmina.Remmina-symbolic.svg, referenced
# by the main window / connection-window sidebar.
if [ -f "$SRC_ROOT/data/desktop/scalable/apps/org.remmina.Remmina-symbolic.svg" ]; then
  mkdir -p "$STAGE/share/icons/hicolor/scalable/apps"
  cp -v "$SRC_ROOT/data/desktop/scalable/apps/org.remmina.Remmina-symbolic.svg" \
        "$STAGE/share/icons/hicolor/scalable/apps/" 2>/dev/null || true
fi

# ---- 7e. Regenerate icon-theme caches AFTER all icons are in place ---------
# Must run after 6/7b/7c/7d so the hicolor cache actually lists the Remmina
# emblems/actions. A cache built before those files were copied makes GTK fail
# to resolve the icons even though the SVG files exist on disk.
if [ -x "$CLANG64_BIN/gtk-update-icon-cache.exe" ]; then
  for theme in Adwaita AdwaitaLegacy hicolor; do
    if [ -d "$STAGE/share/icons/$theme" ]; then
      "$CLANG64_BIN/gtk-update-icon-cache.exe" -f -q "$STAGE/share/icons/$theme" 2>/dev/null || true
    fi
  done
fi

# ---- 8. Translations (74 languages bundled in po/) ---------------------------
bash "$(dirname "$0")/build_translations.sh" "$STAGE/share/locale"

# ---- 8b. CA certificate bundle for TLS (RDP over TLS / WinPR OpenSSL) -------
# MSYS2 OpenSSL has no default CA path on Windows. Without this, FreeRDP's
# TLS certificate verification of the RDP server fails immediately. Ship the
# bundle and let main() set SSL_CERT_FILE to it.
mkdir -p "$STAGE/share/ssl/certs"
if [ -f "$CLANG64_ROOT/etc/ssl/certs/ca-bundle.crt" ]; then
  cp -v "$CLANG64_ROOT/etc/ssl/certs/ca-bundle.crt" "$STAGE/share/ssl/certs/ca-bundle.crt"
fi

# ---- 8c. OpenSSL LEGACY provider (md4/rc4 required by RDP licensing) --------
# MSYS2's FreeRDP is built WITH_INTERNAL_RC4=OFF and relies on OpenSSL for
# RC4/MD4. OpenSSL 3.x moved those legacy algorithms into a separate provider
# module that is NOT loaded by default. Without it, WinPR's crypto layer logs
# "LEGACY provider failed to load", RDP licensing fails in
# license_rc4_with_licenseKey() ("Failed to allocate RC4"), and the connection
# dies with ERROR_CTX_LICENSE_CLIENT_INVALID (0x1B8F) right after NLA succeeds.
# Ship legacy.dll and let main() point OPENSSL_MODULES at this directory.
mkdir -p "$STAGE/share/ssl/modules"
if [ -f "$CLANG64_ROOT/lib/ossl-modules/legacy.dll" ]; then
  cp -v "$CLANG64_ROOT/lib/ossl-modules/legacy.dll" "$STAGE/share/ssl/modules/legacy.dll"
else
  echo "[!] WARNING: OpenSSL legacy.dll not found at $CLANG64_ROOT/lib/ossl-modules/legacy.dll"
fi

# ---- 9. App icon (.ico) for installer and Start Menu shortcut ----------------
if [ -f "$SRC_ROOT/packaging/remmina.ico" ]; then
  cp -v "$SRC_ROOT/packaging/remmina.ico" "$STAGE/remmina.ico"
fi

# ---- 10. Force the freshly built VTE DLL ------------------------------------
# The dependency closure above may resolve libvte-2.91-0.dll from an older
# copy elsewhere on PATH; overwrite it with the one we just built so fixes
# to the PTY read/write paths always ship.
if [ -f "$VTE_ROOT/bin/libvte-2.91-0.dll" ]; then
  cp -f "$VTE_ROOT/bin/libvte-2.91-0.dll" "$STAGE/bin/libvte-2.91-0.dll"
fi

# ---- 11. VcXsrv (local X server for SSH X11 forwarding) ---------------------
# VcXsrv is shipped alongside the source tree in ../vcxsrv (self-contained
# layout under remmina-for-windows). Ship it as an optional installer component.
# remmina_ssh.c starts it on demand (only while an SSH X11 session is active).
# VCXSRV_SRC can be overridden via the environment; fall back to the old
# /d/vcxsrv_tmp/vcxsrv location for compatibility.
VCXSRV_SRC=${VCXSRV_SRC:-$(cd "$SRC_ROOT/.." && pwd)/vcxsrv}
if [ ! -f "$VCXSRV_SRC/vcxsrv.exe" ] && [ -f /d/vcxsrv_tmp/vcxsrv/vcxsrv.exe ]; then
  VCXSRV_SRC=/d/vcxsrv_tmp/vcxsrv
fi
if [ -f "$VCXSRV_SRC/vcxsrv.exe" ]; then
  mkdir -p "$STAGE/vcxsrv"
  # Copy the whole extracted tree: the X server needs fonts, xkbdata, locale,
  # bitmaps and config files (XErrorDB, system.XWinrc, font-dirs, ...) at
  # runtime, not just the .exe/.dll files.
  cp -a "$VCXSRV_SRC"/. "$STAGE/vcxsrv/"
  echo "[+] VcXsrv staged into $STAGE/vcxsrv"
else
  echo "[!] WARNING: VcXsrv not found at $VCXSRV_SRC/vcxsrv.exe (X11 forwarding component will be empty)"
fi

echo "[*] Staging complete: $STAGE"
du -sh "$STAGE"
