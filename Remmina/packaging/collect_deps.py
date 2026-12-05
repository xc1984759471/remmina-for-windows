#!/usr/bin/env python3
"""collect_deps.py - recursively copy all non-system DLL dependencies of a set
of PE binaries from the MSYS2 clang64/bin into a staging bin directory.

Usage: python collect_deps.py <stage_bin_dir> <clang64_bin_dir> <binary> [binary...]
"""
import os
import re
import shutil
import subprocess
import sys

stage_bin = sys.argv[1]
clang64_bin = sys.argv[2]
roots = sys.argv[3:]

objdump = os.path.join(clang64_bin, "objdump.exe")
DLL_NAME = re.compile(r"DLL Name:\s*(\S+\.dll)", re.I)
# Any DLL we can find in clang64/bin is ours to bundle. This includes the
# FFmpeg DLLs (avcodec-62.dll, swscale-9.dll, ...) pulled in by FreeRDP 3,
# which do NOT start with "lib" and were previously missed. Windows system
# DLLs (KERNEL32, api-ms-win-*, ...) are not in clang64/bin and are skipped.
copied = set()
missing = set()
queue = list(roots)


def deps_of(path):
    try:
        out = subprocess.run([objdump, "-p", path], capture_output=True,
                             text=True, timeout=30).stdout
    except Exception:
        return []
    return [m.group(1) for m in DLL_NAME.finditer(out)]


while queue:
    binpath = queue.pop()
    if not os.path.isfile(binpath):
        continue
    for dll in deps_of(binpath):
        key = dll.lower()
        src = os.path.join(clang64_bin, dll)
        if key in copied:
            continue
        if not os.path.isfile(src):
            # System DLLs are not in clang64/bin; only report non-system ones.
            if not dll.lower().startswith(("api-ms-win", "kernel32", "user32",
                                           "advapi32", "gdi32", "ntdll", "shell32",
                                           "shlwapi", "ole32", "oleaut32", "winmm",
                                           "ws2_32", "version", "crypt32", "bcrypt",
                                           "secur32", "rpcrt4", "ncrypt", "credui",
                                           "wtsapi32", "userenv", "setupapi", "winspool")):
                missing.add(dll)
            continue
        dst = os.path.join(stage_bin, dll)
        shutil.copy2(src, dst)
        copied.add(key)
        queue.append(dst)

if missing:
    print("WARNING: DLLs not found in clang64/bin: " + ", ".join(sorted(missing)))
print(f"Copied {len(copied)} runtime DLLs")
