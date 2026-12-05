/*
 * poll.h compatibility stub for MinGW-w64 / MSYS2 clang64.
 * libssh only consumes the POLL* constants; a Winsock-backed poll() is
 * provided for completeness.
 */
#ifndef REMMINA_COMPAT_POLL_H
#define REMMINA_COMPAT_POLL_H

#ifdef _WIN32

#include <winsock2.h>

/* Winsock2 already defines POLLIN/POLLPRI/POLLERR/POLLHUP/POLLNVAL and
 * struct pollfd (as WSAPOLLFD). We only fill the gaps. */
#ifndef POLLOUT
#define POLLOUT (POLLWRNORM | POLLWRBAND)
#endif
#ifndef POLLNVAL
#define POLLNVAL 0x0020
#endif
#ifndef INFTIM
#define INFTIM -1
#endif

static __inline int poll(struct pollfd *fds, unsigned long nfds, int timeout)
{
	return WSAPoll(fds, (ULONG)nfds, timeout);
}

#endif /* _WIN32 */
#endif /* REMMINA_COMPAT_POLL_H */
