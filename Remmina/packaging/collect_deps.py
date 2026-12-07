#!/usr/bin/env python3
"""collect_deps.py - recursively copy all non-system DLL dependencies of a set
of PE binaries into a staging bin directory.

Dependency DLLs are looked up, in order, in:
  1. clang64/bin       (the normal toolchain runtime)
  2. extra search dirs (--dir DIR, repeatable) for DLLs NOT in clang64/bin,
     e.g. the OpenSSL 3 pair needed by libssh/libcurl/libspice while clang64
     itself ships OpenSSL 4 (libcrypto-4/libssl-4). Those dirs live in the
     source tree (packaging/openssl3/) so the bundle stays self-contained and
     never depends on whatever OpenSSL happens to be installed on the build
     machine or the target machine.

Usage:
  python collect_deps.py [--dir EXTRA_DIR ...] <stage_bin_dir> <clang64_bin_dir> <binary> [binary...]
"""
import os
import re
import shutil
import subprocess
import sys

# --- parse args: optional --dir DIR (repeatable) before the positional args ---
extra_dirs = []
args = sys.argv[1:]
while args and args[0] == "--dir":
    if len(args) < 2:
        sys.exit("ERROR: --dir needs a path")
    extra_dirs.append(args.pop(1))
    args.pop(0)
if len(args) < 3:
    sys.exit("ERROR: need <stage_bin_dir> <clang64_bin_dir> <binary> [...]")

stage_bin, clang64_bin, *roots = args
objdump = os.path.join(clang64_bin, "objdump.exe")
DLL_NAME = re.compile(r"DLL Name:\s*(\S+\.dll)", re.I)

# Windows DLLs that legitimately live on the target system and must NOT be
# bundled (and must not be treated as an error when missing from our sources).
SYSTEM = {
    "api-ms-win", "ext-ms-win", "kernel32", "user32", "advapi32", "gdi32",
    "ntdll", "shell32", "shlwapi", "ole32", "oleaut32", "winmm", "ws2_32",
    "version", "crypt32", "bcrypt", "secur32", "rpcrt4", "ncrypt", "credui",
    "wtsapi32", "userenv", "setupapi", "winspool", "ucrtbase", "vcruntime",
    "msvcp", "dwmapi", "uxtheme", "comctl32", "imm32", "wininet", "iphlpapi",
    "psapi", "oleacc", "propsys", "owired", "sspicli", "authz",
    "gdiplus", "msimg32", "wintrust", "cryptui", "dnsapi", "dwrite",
    "hid", "mswsock", "opengl32", "usp10", "wldap32", "comdlg32",
    "dbghelp", "mswsock",
}
def is_system(dll):
    d = dll.lower()
    return any(d.startswith(p) for p in SYSTEM)

copied = set()
missing = set()
from_extra = []
queue = list(roots)


def deps_of(path):
    try:
        out = subprocess.run([objdump, "-p", path], capture_output=True,
                             text=True, timeout=30).stdout
    except Exception:
        return []
    return [m.group(1) for m in DLL_NAME.finditer(out)]


def find_source(dll):
    """Return (path, is_extra) or (None, False). clang64/bin wins."""
    p = os.path.join(clang64_bin, dll)
    if os.path.isfile(p):
        return p, False
    for d in extra_dirs:
        p = os.path.join(d, dll)
        if os.path.isfile(p):
            return p, True
    return None, False


while queue:
    binpath = queue.pop()
    if not os.path.isfile(binpath):
        continue
    for dll in deps_of(binpath):
        key = dll.lower()
        if key in copied:
            continue
        src, is_extra = find_source(dll)
        if not src:
            if not is_system(dll):
                missing.add(dll)
            continue
        dst = os.path.join(stage_bin, dll)
        shutil.copy2(src, dst)
        copied.add(key)
        if is_extra:
            from_extra.append(dll)
        queue.append(dst)

if from_extra:
    print("Bundled from extra dirs (NOT in clang64/bin): " + ", ".join(sorted(set(from_extra))))
if missing:
    print("WARNING: DLLs not found in any source dir (will depend on target system): "
          + ", ".join(sorted(missing)))
print(f"Copied {len(copied)} runtime DLLs")
