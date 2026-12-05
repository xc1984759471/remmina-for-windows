/*
 * win32_compat.h - Minimal POSIX compatibility layer for building Remmina
 * with MSYS2 clang64 (MinGW-w64) on Windows.
 *
 * This header is force-included via CMake (CMAKE_C_FLAGS / -include) so that
 * individual source files do not need editing. It must stay dependency-light
 * and must not clash with glib/GTK headers.
 */
#ifndef REMMINA_WIN32_COMPAT_H
#define REMMINA_WIN32_COMPAT_H

#ifdef _WIN32

/* Winsock2 must come before windows.h; force-including this header first
 * guarantees that ordering. Also provides AF_UNIX on modern Windows. */
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

/* FreeRDP >= 3.2's rail.h defines a TS_RAIL_NIIF enum whose members
 * (NIIF_NONE, NIIF_INFO, ...) collide with the NIIF_* macros in shellapi.h.
 * Pull shellapi.h in early (its include guard then protects later includes)
 * and undefine those macros so the FreeRDP enum can compile. */
#include <shellapi.h>
#ifdef NIIF_NONE
#undef NIIF_NONE
#undef NIIF_INFO
#undef NIIF_WARNING
#undef NIIF_ERROR
#undef NIIF_USER
#undef NIIF_ICON_MASK
#undef NIIF_NOSOUND
#undef NIIF_LARGE_ICON
#undef NIIF_RESPECT_QUIET_TIME
#endif

/* struct sockaddr_un is absent from MinGW-w64 headers but the Windows
 * AF_UNIX transport uses the same layout. */
#ifndef REMMINA_HAS_SOCKADDR_UN
#define REMMINA_HAS_SOCKADDR_UN
struct sockaddr_un {
	unsigned short sun_family;
	char sun_path[108];
};
#endif

#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* ------------------------------------------------------------------ */
/* file descriptor flags that MSVCRT lacks                             */
/* ------------------------------------------------------------------ */
#ifndef O_NONBLOCK
#define O_NONBLOCK 0x4000
#endif
#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif
#ifndef O_NOFOLLOW
#define O_NOFOLLOW 0
#endif
#ifndef O_NOCTTY
#define O_NOCTTY 0
#endif
#ifndef F_GETFL
#define F_GETFL 0
#endif
#ifndef F_SETFL
#define F_SETFL 1
#endif

/* ------------------------------------------------------------------ */
/* pipe(): MSVCRT only provides _pipe(). Keep the POSIX spelling so we  */
/* do not touch the plugins. RDP wraps the read end with WinPR's         */
/* CreateFileDescriptorEvent(), which accepts a CRT fd on Windows.       */
/* ------------------------------------------------------------------ */
#ifndef pipe
#define pipe(fds) _pipe((fds), 4096, _O_BINARY)
#endif

/* ------------------------------------------------------------------ */
/* fcntl(): on Windows CRT there is no real F_GETFL/F_SETFL; the flags  */
/* are consumed by our O_* stubs, so a no-op that returns 0 is enough.  */
/* ------------------------------------------------------------------ */
static __inline int remmina_compat_fcntl(int fd, int cmd, ...)
{
	(void)fd;
	(void)cmd;
	return 0;
}
#ifndef fcntl
#define fcntl remmina_compat_fcntl
#endif

/* ------------------------------------------------------------------ */
/* pread(): positional read implemented with _lseeki64 + _read.         */
/* The RDP clipboard file-transfer path uses it sequentially, so not     */
/* restoring the file offset between calls is acceptable, but we do it   */
/* anyway to preserve POSIX semantics.                                   */
/* ------------------------------------------------------------------ */
static __inline long remmina_compat_pread(int fd, void *buf, size_t count, long long offset)
{
	long long old;
	int r;

	old = _lseeki64(fd, 0, SEEK_CUR);
	if (_lseeki64(fd, offset, SEEK_SET) == -1)
		return -1;
	r = _read(fd, buf, (unsigned int)count);
	_lseeki64(fd, old, SEEK_SET);
	return (long)r;
}
#ifndef pread
#define pread remmina_compat_pread
#endif

/* ------------------------------------------------------------------ */
/* lstat(): Windows has no meaningful POSIX symlink semantics here, and */
/* call sites use 'struct stat' (same as fstat/g_stat). Map to stat so   */
/* the buffer type stays consistent.                                     */
/* ------------------------------------------------------------------ */
#ifndef lstat
#define lstat(path, buf) stat((path), (buf))
#endif

/* ------------------------------------------------------------------ */
/* strcasestr(): case-insensitive substring search.                     */
/* ------------------------------------------------------------------ */
static __inline char *remmina_compat_strcasestr(const char *haystack, const char *needle)
{
	size_t hlen, nlen, i;

	if (!haystack || !needle)
		return NULL;
	hlen = strlen(haystack);
	nlen = strlen(needle);
	if (nlen == 0)
		return (char *)haystack;
	if (nlen > hlen)
		return NULL;
	for (i = 0; i <= hlen - nlen; i++) {
		if (_strnicmp(haystack + i, needle, nlen) == 0)
			return (char *)(haystack + i);
	}
	return NULL;
}
#ifndef strcasestr
#define strcasestr remmina_compat_strcasestr
#endif

/* ------------------------------------------------------------------ */
/* getline(): read a line from a FILE stream.                           */
/* ------------------------------------------------------------------ */
static __inline long remmina_compat_getline(char **lineptr, size_t *n, FILE *stream)
{
	size_t len = 0, cap;
	int c;

	if (!lineptr || !n || !stream)
		return -1;
	if (*lineptr == NULL || *n == 0) {
		cap = 120;
		*lineptr = (char *)malloc(cap);
		if (!*lineptr)
			return -1;
		*n = cap;
	}
	cap = *n;
	while ((c = fgetc(stream)) != EOF) {
		if (len + 1 >= cap) {
			cap *= 2;
			char *tmp = (char *)realloc(*lineptr, cap);
			if (!tmp)
				return -1;
			*lineptr = tmp;
			*n = cap;
		}
		(*lineptr)[len++] = (char)c;
		if (c == '\n')
			break;
	}
	if (len == 0 && c == EOF)
		return -1;
	(*lineptr)[len] = '\0';
	return (long)len;
}
#ifndef getline
#define getline remmina_compat_getline
#endif

/* ------------------------------------------------------------------ */
/* Networking constants/type fixes for Winsock                          */
/* ------------------------------------------------------------------ */
#ifndef SHUT_RDWR
#define SHUT_RDWR 2
#endif
#ifndef SHUT_RD
#define SHUT_RD 0
#endif
#ifndef SHUT_WR
#define SHUT_WR 1
#endif
#ifndef EAI_SYSTEM
#define EAI_SYSTEM (-11)
#endif

/* Winsock's setsockopt/getsockopt take char pointers while POSIX code
 * passes int pointers. Wrap them so existing call sites keep working. */
static __inline int remmina_compat_setsockopt(SOCKET s, int level, int optname,
                                              const void *optval, socklen_t optlen)
{
	return setsockopt(s, level, optname, (const char *)optval, optlen);
}
static __inline int remmina_compat_getsockopt(SOCKET s, int level, int optname,
                                              void *optval, socklen_t *optlen)
{
	return getsockopt(s, level, optname, (char *)optval, optlen);
}
#define setsockopt remmina_compat_setsockopt
#define getsockopt remmina_compat_getsockopt

/* ------------------------------------------------------------------ */
/* GDK Wayland check: Windows GTK3 uses the Win32 backend only.         */
/* ------------------------------------------------------------------ */
#ifndef GDK_IS_WAYLAND_DISPLAY
#define GDK_IS_WAYLAND_DISPLAY(display) (0)
#endif

/* ------------------------------------------------------------------ */
/* socketpair() via Winsock loopback TCP. Returns two connected SOCKET
 * handles (small integers on Windows, safe to store in gint). Used by the
 * SSH interactive shell as the local PTY substitute: one end feeds VTE,
 * the other carries libssh channel data.                              */
/* ------------------------------------------------------------------ */
static __inline int remmina_compat_socketpair(int domain, int type, int protocol, int sv[2])
{
	SOCKET listener, a, b;
	struct sockaddr_in addr;
	int len = sizeof(addr);
	(void)domain; (void)protocol;

	sv[0] = sv[1] = -1;
	listener = socket(AF_INET, SOCK_STREAM, 0);
	if (listener == INVALID_SOCKET)
		return -1;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(0x7F000001); /* 127.0.0.1 */
	addr.sin_port = 0;
	if (bind(listener, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR ||
	    listen(listener, 1) == SOCKET_ERROR ||
	    getsockname(listener, (struct sockaddr *)&addr, &len) == SOCKET_ERROR) {
		closesocket(listener);
		return -1;
	}
	a = socket(AF_INET, SOCK_STREAM, 0);
	if (a == INVALID_SOCKET) { closesocket(listener); return -1; }
	if (connect(a, (struct sockaddr *)&addr, len) == SOCKET_ERROR) {
		closesocket(a); closesocket(listener); return -1;
	}
	b = accept(listener, NULL, NULL);
	closesocket(listener);
	if (b == INVALID_SOCKET) { closesocket(a); return -1; }
	sv[0] = (int)a;
	sv[1] = (int)b;
	return 0;
}
#define socketpair remmina_compat_socketpair

/* Winsock send/recv wrappers taking int descriptors (as stored in gint). */
static __inline ssize_t remmina_compat_recv(int fd, void *buf, size_t len, int flags)
{
	return recv((SOCKET)fd, (char *)buf, (int)len, flags);
}
static __inline ssize_t remmina_compat_send(int fd, const void *buf, size_t len, int flags)
{
	return send((SOCKET)fd, (const char *)buf, (int)len, flags);
}

#endif /* _WIN32 */
#endif /* REMMINA_WIN32_COMPAT_H */
