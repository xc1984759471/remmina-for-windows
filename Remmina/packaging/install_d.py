#!/usr/bin/env python3
"""install_d.py - install the regular installer to D: with the NSIS /D=
parameter, so there is only ever one installer (default C:\Program Files\Remmina).

Usage: python.exe packaging/install_d.py
"""
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
SETUP = os.path.join(HERE, "Remmina-1.4.44-win64-setup.exe")
TARGET = r"D:\Remmina\remmina.exe"
INSTALL_DIR = r"D:\Remmina"


def main():
    if not os.path.isfile(SETUP):
        print(f"[error] missing {SETUP}")
        return 1
    print(f"[install] /S /D={INSTALL_DIR}  (default remains C:\\Program Files\\Remmina)")
    # NSIS requires /D= to be the last argument and the path must not be quoted.
    subprocess.run([SETUP, "/S", f"/D={INSTALL_DIR}"], timeout=600, check=False)
    for _ in range(120):
        if os.path.isfile(TARGET):
            print("[ok]      D:\\Remmina installed via /D= parameter")
            return 0
        time.sleep(0.5)
    print("[warn]    D:\\Remmina not complete after 60s")
    return 1


if __name__ == "__main__":
    sys.exit(main())
