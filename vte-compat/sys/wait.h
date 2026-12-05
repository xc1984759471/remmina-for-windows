#ifndef VTE_COMPAT_SYS_WAIT_H
#define VTE_COMPAT_SYS_WAIT_H
#include <vte_win32.h>
#define WNOHANG 1
#define WUNTRACED 2
#define WIFEXITED(s) (1)
#define WEXITSTATUS(s) (0)
#define WIFSIGNALED(s) (0)
#define WTERMSIG(s) (0)
#endif
