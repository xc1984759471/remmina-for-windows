/*
 * sys/wait.h compatibility stub.
 * Remmina only includes this header (child processes are reaped via GLib's
 * g_child_watch_add), so an empty header is sufficient on Windows.
 */
#ifndef REMMINA_COMPAT_SYS_WAIT_H
#define REMMINA_COMPAT_SYS_WAIT_H

#ifdef _WIN32

#define WNOHANG 1
#define WUNTRACED 2

typedef int pid_t_wait_compat;

#endif /* _WIN32 */
#endif /* REMMINA_COMPAT_SYS_WAIT_H */
