Remmina - Windows port (built with MSYS2 clang64)
Version 1.4.44

This is an unofficial Windows build of Remmina, the GTK+ remote desktop
client. It supports the following protocols:

  * RDP   - via FreeRDP 3 (plugin)
  * VNC   - via libvncclient (plugin)
  * SPICE - via spice-gtk (plugin)
  * SSH   - interactive terminal, tunnels, port forwarding and SFTP file
           transfer (built into core, with VTE 0.68 compiled from source)
  * Credential storage - via Windows Credential Manager / DPAPI (plugin)

INSTALLATION
  Run Remmina-1.4.44-win64-setup.exe. On the Components page choose which
  protocol plugins to install. The Core component is required.

  The default directory is C:\Program Files\Remmina; installing there needs
  administrator rights (right-click the installer -> Run as administrator).
  To install silently to another drive, pass the NSIS /D= parameter as the
  last argument, for example:
      Remmina-1.4.44-win64-setup.exe /S /D=D:\Remmina

LIMITATIONS compared to the Linux original
  - The interactive SSH terminal uses a Winsock socket pair as the local PTY
    substitute (Windows has no POSIX PTY); terminal line discipline comes from
    the remote SSH server. X11 forwarding inside an SSH session is unavailable.
  - VTE 0.68 is built from source (no GTK VTE package exists in clang64); its
    DLL (libvte-2.91-0.dll) ships alongside remmina.exe.
  - WWW, X2Go, NX, Telepathy, Exec and other plugins are not included.
  - "Set as default application" (GDesktopAppInfo) is a no-op on Windows.
  - Keyboard layout sync uses the platform backend rather than XKB.
  - Passwords are stored in Windows Credential Manager (DPAPI-encrypted, per
    user account), the native equivalent of the GNOME keyring; no D-Bus is
    needed. A CA certificate bundle ships under share\ssl\certs and is used
    for RDP/TLS server verification.
  - Native Windows socket I/O is used throughout: Winsock SOCKET handles are
    never passed to the C runtime's read/write/close/fcntl (which only work on
    CRT file descriptors). SSH tunnels, X11/agent sockets, port-forwarding and
    the VNC event pipe use recv/send/closesocket/ioctlsocket instead. Genuine
    CRT file descriptors (the RDP wake-up pipe, file transfers) still use the
    C runtime. This avoids silent connection stalls and socket-handle leaks.
  - The SSH terminal tracks the window size: TIOCSWINSZ/TIOCGWINSZ are backed
    by an in-process winsize table, so maximizing the window grows the terminal
    (the remote side is resized via ssh_channel_change_pty_size).
  - SFTP uploads use the platform-aware basename of the selected local file,
    so on Windows "Z:\dir\file.mp4" is uploaded as "file.mp4", not with its
    full local path as the remote filename.
  - RDP connection failures from FreeRDP are reported with the real error
    code and description in the debugging window (and in the error dialog).
  - All per-user data paths use native separators (g_build_filename). A mixed
    path (C:\...\remmina/group_飞儿云...) made g_file_set_contents fail to set
    permissions on its temp file, breaking profile/password saving for
    non-ASCII connection names; the FreeRDP RDP config/license path is also
    affected, so this fixes RDP license I/O as well.
  - Remmina's own toolbar/action icons (org.remmina.Remmina-*-symbolic) are
    bundled into hicolor/scalable/actions, fixing broken icons in the
    connection window toolbar and sidebar.
  - The RDP worker thread does not use asynchronous pthread cancellation on
    Windows; winpthread's async cancel could inject an exception while a GLib
    lock was held, freezing the UI when closing a failed connection window.

RUNTIME DATA
  GTK icon themes, GLib schemas and the GDK-pixbuf loader cache are installed
  under the Remmina directory. Do not move remmina.exe away from its folder.

SOURCE & LICENSE
  Remmina is free software licensed under the GNU GPL v2 or later
  (see LICENSE.txt). This Windows build includes third-party components under
  their own licenses -- see THIRD-PARTY-LICENSES.txt for the full list
  (VTE: LGPLv3/GPLv3, VcXsrv: GPLv3, FFmpeg: GPLv3, x265: GPL,
  FreeRDP/OpenSSL: Apache-2.0, GTK3/GLib: LGPLv2.1+, and others).
  Adaptations for Windows are documented in the repository's
  "与官方原版差异说明.md".
  Source: https://gitlab.com/Remmina/Remmina
