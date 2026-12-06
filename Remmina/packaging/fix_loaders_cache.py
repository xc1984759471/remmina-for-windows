#!/usr/bin/env python3
"""fix_loaders_cache.py - make gdk-pixbuf's loaders.cache relocatable.

gdk-pixbuf 2.44's gdk-pixbuf-query-loaders.exe canonicalises every DLL path it
is given into an ABSOLUTE path before writing loaders.cache.  When the cache is
generated inside packaging/stage on the build machine, the file ends up with
paths like:

    "C:/Users/<user>/.../packaging/stage/lib/gdk-pixbuf-2.0/2.10.0/loaders/png.dll"

Those paths are valid only on the build machine.  After the NSIS installer
copies the stage tree to the user's install directory (e.g. D:\\Remmina), the
absolute paths still point back to the (now missing) staging directory, so
GTK cannot load any image loader and remmina.exe aborts during startup with
0xc0000409 in ucrtbase.dll.

Remmina's main() calls SetCurrentDirectory() to the executable directory, so
all runtime resources are resolved relative to the install root.  This script
rewrites each loader path in the cache to be relative to that install root,
e.g.

    "lib/gdk-pixbuf-2.0/2.10.0/loaders/png.dll"

which works no matter which drive/directory the app is installed to.

Usage: python fix_loaders_cache.py <loaders.cache>
"""
import os
import re
import sys

CACHE = sys.argv[1]
if not os.path.isfile(CACHE):
    print(f"[fix-loaders-cache] no cache at {CACHE}, nothing to do")
    sys.exit(0)

with open(CACHE, "r", encoding="utf-8", errors="replace") as f:
    text = f.read()

# A loader line is a quoted path ending in <dir>/<name>.dll.  Replace any
# absolute (drive-letter or UNC) path with the path relative to the install
# root, i.e. keep only the "lib/gdk-pixbuf-2.0/.../loaders/<name>.dll" tail.
# Accept both / and \ separators and both quote styles.
pat = re.compile(
    r'"((?:[A-Za-z]:[\\/]|\\\\).*?'
    r'((?:lib[\\/])?gdk-pixbuf-2\.0[\\/]2\.10\.0[\\/]loaders[\\/][^"\\/]+\.dll))"',
    re.IGNORECASE,
)

def repl(m):
    rel = m.group(2).replace("\\", "/")
    if not rel.startswith("lib/"):
        rel = "lib/" + rel
    return '"' + rel + '"'

fixed = pat.sub(repl, text)
changed = fixed != text

with open(CACHE, "w", encoding="utf-8") as f:
    f.write(fixed)

if changed:
    print("[fix-loaders-cache] rewrote loader paths to install-root-relative")
else:
    print("[fix-loaders-cache] cache already relative / no absolute paths found")
