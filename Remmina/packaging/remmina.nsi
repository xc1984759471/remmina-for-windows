; remmina.nsi - NSIS installer for the Windows port of Remmina
; Build with:  makensis remmina.nsi
;
; Components (selectable on the installer's Components page):
;   - Core (mandatory): remmina.exe + all shared GTK/GLib/Curl runtime DLLs,
;     icon themes, schemas, loader cache. SSH and SFTP are compiled into the
;     core executable, so they are always installed with Core.
;   - RDP / VNC / SPICE / Secret store: their plugin DLLs (shared runtime DLLs
;     already come with Core).
;
; Requires the staging tree produced by deploy_stage.sh (packaging/stage).

!include "MUI2.nsh"
!include "FileFunc.nsh"

;---------------------------------------------------------------------
; Metadata
;---------------------------------------------------------------------
Name            "Remmina (Windows port)"
OutFile         "Remmina-1.4.44-win64-setup.exe"
; Default install directory. The app is fully relocatable, so an automated
; install can override it with the NSIS /D= parameter, e.g.:
;   Remmina-1.4.44-win64-setup.exe /S /D=D:\Remmina
; Installing to the default Program Files path requires running the installer
; as administrator (right-click -> Run as administrator).
InstallDir      "C:\Program Files\Remmina"
RequestExecutionLevel user
SetCompressor    /SOLID lzma

VIProductVersion "1.4.44.0"
VIAddVersionKey  "ProductName"     "Remmina"
VIAddVersionKey  "ProductVersion"  "1.4.44"
VIAddVersionKey  "FileDescription" "Remmina remote desktop client (Windows port)"
VIAddVersionKey  "FileVersion"     "1.4.44.0"
VIAddVersionKey  "LegalCopyright"  "Copyright (C) Remmina contributors. GPL v2."

;---------------------------------------------------------------------
; Interface
;---------------------------------------------------------------------
!define MUI_ABORTWARNING
; Use Remmina's own icon for the installer, uninstaller and shortcuts.
!define MUI_ICON "remmina.ico"
!define MUI_UNICON "remmina.ico"

; Start Menu program group
!define REMMINA_SM_GROUP "Remmina"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "LICENSE.txt"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "SimpChinese"

;---------------------------------------------------------------------
; Helper: stage directory (relative to this .nsi)
;---------------------------------------------------------------------
!define STAGE "stage"

;=====================================================================
; Core (mandatory)
;=====================================================================
Section "Remmina Core (SSH / SFTP built in)" SEC_CORE
  SectionIn RO
  SetOutPath "$INSTDIR"

  ; Main executable
  File "${STAGE}\bin\remmina.exe"

  ; All shared runtime DLLs (already a complete transitive closure).
  File "${STAGE}\bin\*.dll"

  ; GTK / GLib data: schemas, icon themes (incl. Remmina app icon), locale
  SetOutPath "$INSTDIR\share"
  File /r "${STAGE}\share\*"
  SetOutPath "$INSTDIR\etc"
  File /r "${STAGE}\etc\*"
  ; lib/gdk-pixbuf-2.0 (loaders + cache). Plugin DLLs are installed by their
  ; own sections into $INSTDIR\lib\remmina\plugins.
  SetOutPath "$INSTDIR\lib"
  File /r "${STAGE}\lib\gdk-pixbuf-2.0"

  ; License / readme + app icon
  SetOutPath "$INSTDIR"
  File "LICENSE.txt"
  File "THIRD-PARTY-LICENSES.txt"
  File "README.txt"
  File "remmina.ico"

  ; Start Menu shortcut (with Remmina icon)
  CreateDirectory "$SMPROGRAMS\${REMMINA_SM_GROUP}"
  CreateShortcut "$SMPROGRAMS\${REMMINA_SM_GROUP}\Remmina.lnk" \
                 "$INSTDIR\remmina.exe" "" "$INSTDIR\remmina.ico" 0 \
                 SW_SHOWNORMAL "" "Remmina remote desktop client"
  CreateShortcut "$SMPROGRAMS\${REMMINA_SM_GROUP}\Uninstall Remmina.lnk" \
                 "$INSTDIR\uninstall.exe" "" "$INSTDIR\uninstall.exe" 0

  ; Uninstaller + registry. When installed elevated into Program Files we
  ; register machine-wide; for the /D= test installs (no admin) fall back to
  ; the per-user hive so the entry still appears in Apps & features.
  ClearErrors
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Remmina" \
                   "DisplayName"     "Remmina (Windows port)"
  IfErrors hklm_failed hklm_ok
hklm_ok:
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Remmina" \
                   "UninstallString" "$\"$INSTDIR\uninstall.exe$\""
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Remmina" \
                   "DisplayVersion"  "1.4.44"
  WriteRegStr HKLM "Software\Remmina" "InstallDir" "$INSTDIR"
  Goto registry_done
hklm_failed:
  ClearErrors
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\Remmina" \
                   "DisplayName"     "Remmina (Windows port)"
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\Remmina" \
                   "UninstallString" "$\"$INSTDIR\uninstall.exe$\""
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\Remmina" \
                   "DisplayVersion"  "1.4.44"
  WriteRegStr HKCU "Software\Remmina" "InstallDir" "$INSTDIR"
registry_done:
  ClearErrors
  WriteUninstaller "$INSTDIR\uninstall.exe"
SectionEnd

;=====================================================================
; Optional protocol plugins
;=====================================================================
Section "RDP plugin (FreeRDP 3)" SEC_RDP
  SetOutPath "$INSTDIR\lib\remmina\plugins"
  File "${STAGE}\lib\remmina\plugins\remmina-plugin-rdp.dll"
SectionEnd

Section "VNC plugin (libvncclient)" SEC_VNC
  SetOutPath "$INSTDIR\lib\remmina\plugins"
  File "${STAGE}\lib\remmina\plugins\remmina-plugin-vnc.dll"
SectionEnd

Section "SPICE plugin" SEC_SPICE
  SetOutPath "$INSTDIR\lib\remmina\plugins"
  File "${STAGE}\lib\remmina\plugins\remmina-plugin-spice.dll"
SectionEnd

Section "Credential storage (libsecret)" SEC_SECRET
  SetOutPath "$INSTDIR\lib\remmina\plugins"
  File "${STAGE}\lib\remmina\plugins\remmina-plugin-secret.dll"
SectionEnd

Section "VcXsrv (SSH X11 forwarding)" SEC_VCXSRV
  ; Bundled X server. Remmina starts it automatically only while an SSH
  ; session with X11 forwarding is connected, then stops it on disconnect.
  SetOutPath "$INSTDIR\vcxsrv"
  File /r "${STAGE}\vcxsrv\*"
SectionEnd

;---------------------------------------------------------------------
; Section descriptions
;---------------------------------------------------------------------
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_CORE}   "Main program. SSH and SFTP are built into the core. Required."
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_RDP}    "Microsoft RDP protocol support via FreeRDP 3."
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_VNC}    "VNC / RFB protocol support."
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_SPICE}  "SPICE protocol support."
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_SECRET} "Stores connection passwords in the system keyring."
  !insertmacro MUI_DESCRIPTION_TEXT ${SEC_VCXSRV} "Local X server (VcXsrv) enabling SSH X11 forwarding of remote GUI apps. Started only while connected."
!insertmacro MUI_FUNCTION_DESCRIPTION_END
; Note: MUI selects all non-RO components by default, so VcXsrv is checked
; out of the box; users can uncheck it on the Components page.

;---------------------------------------------------------------------
; Uninstaller
;---------------------------------------------------------------------
Section "Uninstall"
  ; Start Menu shortcuts and program group
  Delete "$SMPROGRAMS\${REMMINA_SM_GROUP}\Remmina.lnk"
  Delete "$SMPROGRAMS\${REMMINA_SM_GROUP}\Uninstall Remmina.lnk"
  RMDir "$SMPROGRAMS\${REMMINA_SM_GROUP}"

  Delete "$INSTDIR\uninstall.exe"
  Delete "$INSTDIR\remmina.exe"
  Delete "$INSTDIR\*.dll"
  Delete "$INSTDIR\LICENSE.txt"
  Delete "$INSTDIR\THIRD-PARTY-LICENSES.txt"
  Delete "$INSTDIR\README.txt"
  Delete "$INSTDIR\remmina.ico"
  Delete "$INSTDIR\lib\remmina\plugins\remmina-plugin-rdp.dll"
  Delete "$INSTDIR\lib\remmina\plugins\remmina-plugin-vnc.dll"
  Delete "$INSTDIR\lib\remmina\plugins\remmina-plugin-spice.dll"
  Delete "$INSTDIR\lib\remmina\plugins\remmina-plugin-secret.dll"
  RMDir /r "$INSTDIR\vcxsrv"
  RMDir /r "$INSTDIR\share"
  RMDir /r "$INSTDIR\etc"
  RMDir /r "$INSTDIR\lib"
  RMDir "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Remmina"
  DeleteRegKey HKLM "Software\Remmina"
  DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\Remmina"
  DeleteRegKey HKCU "Software\Remmina"
SectionEnd
