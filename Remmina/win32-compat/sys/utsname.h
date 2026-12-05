/*
 * sys/utsname.h compatibility stub backed by Win32 APIs.
 * Returns real system information so remain consistent with Linux's uname().
 */
#ifndef REMMINA_COMPAT_SYS_UTSNAME_H
#define REMMINA_COMPAT_SYS_UTSNAME_H

#ifdef _WIN32

#include <windows.h>
#include <stdio.h>

struct utsname {
	char sysname[65];
	char nodename[65];
	char release[65];
	char version[65];
	char machine[65];
};

static __inline int uname(struct utsname *u)
{
	SYSTEM_INFO si;
	OSVERSIONINFOW osv;
	DWORD size;
	HKEY hkey;
	char buf[64];

	if (!u)
		return -1;

	GetSystemInfo(&si);
	osv.dwOSVersionInfoSize = sizeof(osv);
	GetVersionExW(&osv);

	/* sysname: like "MINGW64_NT-10.0" on MSYS2, but use "Windows" for clarity */
	snprintf(u->sysname, sizeof(u->sysname), "Windows");

	/* nodename: computer name */
	size = sizeof(u->nodename) - 1;
	if (!GetComputerNameA(u->nodename, &size))
		u->nodename[0] = '\0';

	/* release / version: read the real build from the registry when possible */
	snprintf(u->release, sizeof(u->release), "%u.%u.%u",
	         (unsigned)osv.dwMajorVersion, (unsigned)osv.dwMinorVersion,
	         (unsigned)osv.dwBuildNumber);
	if (RegOpenKeyExA(HKEY_LOCAL_MACHINE,
	                  "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
	                  0, KEY_QUERY_VALUE, &hkey) == ERROR_SUCCESS) {
		DWORD dw = sizeof(buf);
		if (RegQueryValueExA(hkey, "DisplayVersion", NULL, NULL,
		                     (LPBYTE)buf, &dw) == ERROR_SUCCESS)
			snprintf(u->version, sizeof(u->version), "%s", buf);
		else
			snprintf(u->version, sizeof(u->version), "Build %u",
			         (unsigned)osv.dwBuildNumber);
		RegCloseKey(hkey);
	} else {
		snprintf(u->version, sizeof(u->version), "Build %u",
		         (unsigned)osv.dwBuildNumber);
	}

	/* machine: map Win32 processor architecture to uname -m style */
	switch (si.wProcessorArchitecture) {
	case PROCESSOR_ARCHITECTURE_AMD64:
		snprintf(u->machine, sizeof(u->machine), "x86_64");
		break;
	case PROCESSOR_ARCHITECTURE_ARM64:
		snprintf(u->machine, sizeof(u->machine), "aarch64");
		break;
	case PROCESSOR_ARCHITECTURE_INTEL:
		snprintf(u->machine, sizeof(u->machine), "i686");
		break;
	default:
		snprintf(u->machine, sizeof(u->machine), "unknown");
		break;
	}

	return 0;
}

#endif /* _WIN32 */
#endif /* REMMINA_COMPAT_SYS_UTSNAME_H */
