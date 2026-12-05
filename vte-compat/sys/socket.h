#ifndef VTE_COMPAT_SYS_SOCKET_H
#define VTE_COMPAT_SYS_SOCKET_H
#include <vte_win32.h>

#ifndef AF_UNIX
#define AF_UNIX 1
#define PF_UNIX AF_UNIX
#endif
#ifndef SOCK_STREAM
#define SOCK_STREAM 1
#define SOCK_DGRAM  2
#endif
#ifndef SHUT_RDWR
#define SHUT_RDWR 2
#endif

#ifdef __cplusplus
extern "C" {
#endif
static __inline int vte_socketpair_stub(int d, int t, int p, int fds[2]) { (void)d;(void)t;(void)p; fds[0]=-1; fds[1]=-1; return -1; }
#define socketpair(d,t,p,fds) vte_socketpair_stub((d),(t),(p),(fds))
#ifdef __cplusplus
}
#endif
#endif
