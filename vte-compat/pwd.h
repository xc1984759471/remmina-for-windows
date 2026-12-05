#ifndef VTE_COMPAT_PWD_H
#define VTE_COMPAT_PWD_H
#include <vte_win32.h>
struct passwd {
    char *pw_name;
    char *pw_passwd;
    unsigned int pw_uid;
    unsigned int pw_gid;
    char *pw_gecos;
    char *pw_dir;
    char *pw_shell;
};
#ifdef __cplusplus
extern "C" {
#endif
static __inline struct passwd *getpwuid(unsigned int uid) { (void)uid; return NULL; }
static __inline struct passwd *getpwnam(const char *name) { (void)name; return NULL; }
#ifdef __cplusplus
}
#endif
#endif
