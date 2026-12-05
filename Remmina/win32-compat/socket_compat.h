/*
 * socket_compat.h - Native socket I/O helpers.
 *
 * On Windows a Winsock SOCKET is NOT a C runtime file descriptor. Calling the
 * POSIX/MSVCRT spellings (read/write/close/fcntl) on a SOCKET silently fails
 * or corrupts state because MSVCRT uses a completely separate fd table. This
 * header centralizes the correct native calls so that socket code never goes
 * through the CRT-fd compatibility stubs in win32_compat.h.
 *
 * CRT file descriptors (pipes from pipe()/_pipe(), files from open()/g_open)
 * must keep using read/write/close and are deliberately NOT touched here.
 *
 * Force-included into every translation unit via CMAKE_C_FLAGS.
 */
#ifndef REMMINA_SOCKET_COMPAT_H
#define REMMINA_SOCKET_COMPAT_H

#ifdef _WIN32

#include <winsock2.h>

/* ssize_t-style return; Winsock recv/send return int (SOCKET_ERROR on error). */
static __inline int remmina_sock_recv(int fd, void *buf, size_t len, int flags)
{
	return recv((SOCKET)fd, (char *)buf, (int)len, flags);
}

static __inline int remmina_sock_send(int fd, const void *buf, size_t len, int flags)
{
	return send((SOCKET)fd, (const char *)buf, (int)len, flags);
}

static __inline int remmina_sock_close(int fd)
{
	return closesocket((SOCKET)fd);
}

/* FIONBIO is the native Winsock equivalent of fcntl(F_SETFL, O_NONBLOCK). */
static __inline int remmina_sock_set_nonblock(int fd, int nonblock)
{
	u_long mode = nonblock ? 1UL : 0UL;
	return ioctlsocket((SOCKET)fd, FIONBIO, &mode);
}

/* WSAEWOULDBLOCK is Winsock's equivalent of POSIX EAGAIN/EWOULDBLOCK. */
#define remmina_sock_errno()        (WSAGetLastError())
#define remmina_sock_wouldblock(e)  ((e) == WSAEWOULDBLOCK)

#else /* !_WIN32: map straight to POSIX, no behavior change */

#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>

/* On POSIX the SSH "socket" may in fact be a PTY descriptor, for which
 * recv()/send() return ENOTSOCK. Keep the original read()/write() spelling so
 * Linux behavior is byte-for-byte identical; only Windows needs Winsock I/O. */
static __inline ssize_t remmina_sock_recv(int fd, void *buf, size_t len, int flags)
{
	(void)flags;
	return read(fd, buf, len);
}

static __inline ssize_t remmina_sock_send(int fd, const void *buf, size_t len, int flags)
{
	(void)flags;
	return write(fd, buf, len);
}

static __inline int remmina_sock_close(int fd)
{
	return close(fd);
}

static __inline int remmina_sock_set_nonblock(int fd, int nonblock)
{
	int flags = fcntl(fd, F_GETFL, 0);
	if (flags < 0)
		return -1;
	return fcntl(fd, F_SETFL, nonblock ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK));
}

#define remmina_sock_errno()        (errno)
#define remmina_sock_wouldblock(e)  ((e) == EAGAIN || (e) == EWOULDBLOCK)

#endif /* _WIN32 */
#endif /* REMMINA_SOCKET_COMPAT_H */
