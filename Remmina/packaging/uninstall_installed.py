#!/usr/bin/env python3
"""uninstall_installed.py - silently uninstall every installed Remmina build
before a rebuild, so no manual cleanup is needed.

Reads the install location from the registry (HKLM for elevated installs,
HKCU for /D= installs) and also probes the usual default folders.
Only folders that actually contain uninstall.exe are touched.

Run from MSYS2 clang64 shell:
    python.exe packaging/uninstall_installed.py
"""
import os
import subprocess
import sys
import time
import winreg

REG_ENTRIES = [
    (winreg.HKEY_LOCAL_MACHINE, r"Software\Remmina"),
    (winreg.HKEY_CURRENT_USER, r"Software\Remmina"),
]
DEFAULT_DIRS = [
    r"D:\Remmina",
    r"C:\Program Files\Remmina",
    r"C:\Program Files (x86)\Remmina",
]


def reg_install_dir(root, path):
    try:
        with winreg.OpenKey(root, path) as key:
            return winreg.QueryValueEx(key, "InstallDir")[0]
    except OSError:
        return None


def collect_dirs():
    dirs = []
    for root, path in REG_ENTRIES:
        value = reg_install_dir(root, path)
        if value:
            dirs.append(value)
    dirs.extend(DEFAULT_DIRS)
    seen = set()
    result = []
    for d in dirs:
        d = os.path.normpath(d)
        if d.lower() not in seen:
            seen.add(d.lower())
            result.append(d)
    return result


def uninstall(directory):
    uninstaller = os.path.join(directory, "uninstall.exe")
    if not os.path.isfile(uninstaller):
        print(f"[skip]    {directory} (not installed)")
        return True
    print(f"[uninstall] {directory}")
    try:
        subprocess.run([uninstaller, "/S"], timeout=300, check=False)
    except Exception as exc:  # noqa: BLE001 - report and keep going
        print(f"           launcher error: {exc}")
    # NSIS copies itself to %TEMP% and exits; the child process can keep
    # deleting files after the launcher returned, so wait for the directory
    # itself to disappear (not just uninstall.exe).
    for _ in range(60):
        if not os.path.exists(directory):
            break
        time.sleep(0.5)
    if os.path.exists(directory):
        print(f"[warn]    {directory} still present (probably needs admin rights)")
        return False
    print(f"[ok]      {directory} removed")
    return True


def main():
    # A failure here must never block a rebuild: the C: build needs admin
    # rights to uninstall, and the user may simply not have it right now.
    for directory in collect_dirs():
        uninstall(directory)
    return 0


if __name__ == "__main__":
    sys.exit(main())
