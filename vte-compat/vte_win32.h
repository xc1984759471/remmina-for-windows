/*
 * vte_win32.h - minimal POSIX compatibility shim to compile VTE 0.68 with
 * MSYS2 clang64 (MinGW-w64 headers).  Injected globally via CPPFLAGS
 * '-include vte_win32.h'.  VTE's internal PTY/spawn code is never used by
 * Remmina (it feeds libssh's fd via vte_terminal_set_pty); these stubs exist
 * mainly to satisfy meson's required-function probes and to let the library
 * compile and link.
 */
#ifndef VTE_WIN32_H
#define VTE_WIN32_H

#ifdef _WIN32

#include <windows.h>
#include <io.h>
#include <process.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include <sys/types.h>

#ifndef STDIN_FILENO
#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#endif

/* pid_t is provided by MinGW's <sys/types.h> (as _pid_t). Do not redefine. */

/* ---- termios ------------------------------------------------------------- */
#ifndef TERMIOS_DEFINED
#define TERMIOS_DEFINED
typedef unsigned int tcflag_t;
typedef unsigned char cc_t;
typedef unsigned int speed_t;
#define NCCS 32
struct termios {
    tcflag_t c_iflag, c_oflag, c_cflag, c_lflag;
    cc_t c_line;
    cc_t c_cc[NCCS];
    speed_t c_ispeed, c_ospeed;
};
#endif

#define TCSANOW   0
#define TCSADRAIN 1
#define TCSAFLUSH 2
#define TCOOFF    0
#define TCOON     1
#define TCIOFF    2
#define TCION     3

#define IGNPAR 0000004
#define PARMRK 0000010
#define INPCK  0000020
#define ISTRIP 0000040
#define INLCR  0000100
#define IGNCR  0000200
#define ICRNL  0000400
#define IXON   0002000
#define IXOFF  0010000
#define IXANY  0004000
#define IGNBRK 0000001
#define BRKINT 0000002
#define PARENB 0000400
#define PARODD 0001000
#define HUPCL  0002000
#define CLOCAL 0004000
#define CREAD  0000200
#define CSIZE  0000060
#define CS5    0000000
#define CS6    0000020
#define CS7    0000040
#define CS8    0000060
#define STOPB  0000100
#define ISIG   0000001
#define ICANON 0000002
#define ECHO   0000010
#define ECHOE  0000020
#define ECHOK  0000040
#define ECHONL 0000100
#define NOFLSH 0000200
#define TOSTOP 0000400
#define IEXTEN 0100000
#define VINTR   0
#define VQUIT   1
#define VERASE  2
#define VKILL   3
#define VEOF    4
#define VTIME   5
#define VMIN    6
#define VSWTC   7
#define VSTART  8
#define VSTOP   9
#define VSUSP   10
#define VEOL    11
#define VREPRINT 12
#define VDISCARD 13
#define VWERASE  14
#define VLNEXT   15
#define VEOL2    16
#define B0 0
#define B9600 9
#define B38400 13
#define EXTA 14
#define EXTB 15

/* ---- ioctl --------------------------------------------------------------- */
#define TIOCGWINSZ 0x5413
#define TIOCSWINSZ 0x5414
struct winsize {
    unsigned short ws_row, ws_col, ws_xpixel, ws_ypixel;
};

/* Remmina feeds libssh's socket fd into VTE via vte_terminal_set_pty()
 * (foreign PTY). On Windows a SOCKET is not a real PTY, so there is no
 * kernel winsize to ioctl(). VTE's Terminal::set_size() calls
 * ioctl(TIOCSWINSZ) and then refresh_size() calls ioctl(TIOCGWINSZ); when
 * both failed (the old stub returned -1) m_row_count stayed at its initial
 * value (25), so a maximized SSH window only rendered the top ~25 rows and
 * left the rest blank.
 *
 * Keep a small fd -> winsize table so TIOCSWINSZ/TIOCGWINSZ round-trip the
 * dimensions VTE asks for. The remote side is resized independently by
 * remmina_ssh_shell_set_size() -> ssh_channel_change_pty_size(), so this
 * table only needs to make VTE's local screen buffer grow with the window.
 * Fixed-size static storage avoids any C++/GLib init-order dependency. */
#define VTE_WINSZ_SLOTS 64
typedef struct {
    int fd;
    struct winsize ws;
} vte_winsize_slot;

static vte_winsize_slot vte_winsize_table[VTE_WINSZ_SLOTS];
static int vte_winsize_used = 0;

static __inline vte_winsize_slot *vte_winsize_lookup(int fd, int create)
{
    int i;
    for (i = 0; i < vte_winsize_used; i++)
        if (vte_winsize_table[i].fd == fd)
            return &vte_winsize_table[i];
    if (!create || vte_winsize_used >= VTE_WINSZ_SLOTS)
        return NULL;
    i = vte_winsize_used++;
    vte_winsize_table[i].fd = fd;
    memset(&vte_winsize_table[i].ws, 0, sizeof(struct winsize));
    return &vte_winsize_table[i];
}

/* ---- POSIX function stubs (VTE internal PTY path, not used by Remmina) --- */
#ifdef __cplusplus
extern "C" {
#endif

static __inline int posix_openpt(int oflags) { (void)oflags; return -1; }
static __inline int grantpt(int fd) { (void)fd; return 0; }
static __inline int unlockpt(int fd) { (void)fd; return 0; }
static __inline char *ptsname(int fd) { (void)fd; return NULL; }
static __inline int tcgetattr(int fd, struct termios *t) { (void)fd; (void)t; return -1; }
static __inline int tcsetattr(int fd, int a, const struct termios *t) { (void)fd;(void)a;(void)t; return -1; }
static __inline speed_t cfgetospeed(const struct termios *t) { (void)t; return B9600; }
static __inline speed_t cfgetispeed(const struct termios *t) { (void)t; return B9600; }
static __inline int cfsetospeed(struct termios *t, speed_t s) { (void)t;(void)s; return 0; }
static __inline int cfsetispeed(struct termios *t, speed_t s) { (void)t;(void)s; return 0; }
static __inline void cfmakeraw(struct termios *t) { (void)t; }
static __inline int tcdrain(int fd) { (void)fd; return 0; }
static __inline int tcflush(int fd, int q) { (void)fd;(void)q; return 0; }
static __inline int tcflow(int fd, int a) { (void)fd;(void)a; return 0; }
static __inline int tcsendbreak(int fd, int d) { (void)fd;(void)d; return 0; }
#ifndef _WIN32_FORK_STUB
#define _WIN32_FORK_STUB
static __inline pid_t fork(void) { return -1; }
#endif
static __inline int setsid(void) { return -1; }
static __inline int waitpid(pid_t p, int *s, int o) { (void)p;(void)s;(void)o; return -1; }
static __inline pid_t getpgid(pid_t p) { (void)p; return -1; }
static __inline pid_t getpgrp(void) { return -1; }
static __inline int kill(pid_t p, int s) { (void)p;(void)s; return -1; }
static __inline int getuid(void) { return 0; }
static __inline int geteuid(void) { return 0; }
/* resource limits */
typedef unsigned long long rlim_t;
#define RLIM_INFINITY ((rlim_t)-1)
struct rlimit { rlim_t rlim_cur, rlim_max; };
static __inline int getrlimit(int r, struct rlimit *l) { (void)r; if(l){l->rlim_cur=RLIM_INFINITY;l->rlim_max=RLIM_INFINITY;} return 0; }
static __inline int setrlimit(int r, const struct rlimit *l) { (void)r;(void)l; return 0; }
static __inline void explicit_bzero(void *p, size_t n) { SecureZeroMemory(p, n); }
static __inline int ioctl(int fd, unsigned long req, ...)
{
    va_list ap;
    void *arg;
    vte_winsize_slot *slot;

    va_start(ap, req);
    arg = va_arg(ap, void *);
    va_end(ap);

    if (req == TIOCSWINSZ) {
        if (!arg)
            return -1;
        slot = vte_winsize_lookup(fd, TRUE);
        if (!slot)
            return -1;
        slot->ws = *(struct winsize *)arg;
        return 0;
    }
    if (req == TIOCGWINSZ) {
        if (!arg)
            return -1;
        slot = vte_winsize_lookup(fd, FALSE);
        if (!slot)
            return -1;
        *(struct winsize *)arg = slot->ws;
        return 0;
    }
    return -1;
}

#ifdef __cplusplus
}
#endif

/* ---- fcntl ---------------------------------------------------------------- */
#ifndef F_DUPFD
#define F_DUPFD      0
#define F_GETFD      1
#define F_SETFD      2
#define F_GETFL      3
#define F_SETFL      4
#define F_DUPFD_CLOEXEC 1030
#define FD_CLOEXEC   1
#endif
#ifndef O_NONBLOCK
#define O_NONBLOCK   0x4000
#define O_NDELAY     O_NONBLOCK
#endif
#ifndef O_NOCTTY
#define O_NOCTTY     0x8000
#define O_CLOEXEC    0x100000
#endif
static __inline int fcntl(int fd, int cmd, ...) { (void)fd;(void)cmd; return 0; }

/* ---- signal numbers used by VTE ------------------------------------------ */
#ifndef SIGHUP
#define SIGHUP 1
#define SIGINT 2
#define SIGQUIT 3
#define SIGILL 4
#define SIGTRAP 5
#define SIGABRT 6
#define SIGBUS 7
#define SIGFPE 8
#define SIGKILL 9
#define SIGSEGV 11
#define SIGPIPE 13
#define SIGALRM 14
#define SIGTERM 15
#define SIGCHLD 17
#define SIGCONT 18
#define SIGSTOP 19
#define SIGTSTP 20
#define SIGTTIN 21
#define SIGTTOU 22
#define SIGWINCH 28
#endif

/* MinGW calls the signal set type _sigset_t; alias it to POSIX sigset_t */
#ifndef VTE_SIGSET_DEFINED
#define VTE_SIGSET_DEFINED
typedef _sigset_t sigset_t;
static __inline int sigemptyset(sigset_t *set) { if(set) *set = 0; return 0; }
static __inline int sigfillset(sigset_t *set) { if(set) *set = (sigset_t)-1; return 0; }
static __inline int sigaddset(sigset_t *set, int s) { (void)set;(void)s; return 0; }
static __inline int sigdelset(sigset_t *set, int s) { (void)set;(void)s; return 0; }
static __inline int sigismember(const sigset_t *s, int sig) { (void)s;(void)sig; return 0; }
static __inline int sigprocmask(int h, const sigset_t *s, sigset_t *o) { (void)h;(void)s;(void)o; return 0; }
#endif

/* pread/pwrite: MinGW's _pread/_pwrite have different signatures; wrap them.
 * Define HAVE_PREAD/HAVE_PWRITE so VTE's own incompatible fallbacks are skipped. */
#ifndef HAVE_PREAD
#define HAVE_PREAD 1
#endif
#ifndef HAVE_PWRITE
#define HAVE_PWRITE 1
#endif
static __inline long vte_pread_stub(int fd, void *buf, size_t n, long long off) { (void)fd;(void)buf;(void)n;(void)off; return -1; }
static __inline long vte_pwrite_stub(int fd, const void *buf, size_t n, long long off) { (void)fd;(void)buf;(void)n;(void)off; return -1; }
#define pread(fd,buf,n,off)  vte_pread_stub((fd),(buf),(n),(off))
#define pwrite(fd,buf,n,off) vte_pwrite_stub((fd),(buf),(n),(off))

/* wait status macros */
#define W_EXITCODE(ret,sig) (((ret) << 8) | (sig))

#endif /* _WIN32 */
#endif /* VTE_WIN32_H */
