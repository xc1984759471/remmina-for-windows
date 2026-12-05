/*
 * glib-unix.h compatibility for VTE on Windows/MSYS2 clang64.
 * VTE uses only g_unix_open_pipe() and g_unix_fd_add_full().
 * Implemented on top of Win32 CRT pipe() and GLib GIOChannel fd watch.
 */
#ifndef VTE_COMPAT_GLIB_UNIX_H
#define VTE_COMPAT_GLIB_UNIX_H

#include <glib.h>
#include <gio/gio.h>

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#include <winsock2.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef gboolean (*GUnixFDSourceFunc)(gint fd, GIOCondition condition, gpointer data);

static inline gboolean
g_unix_open_pipe(gint *fds, gint flags, GError **error)
{
        if (_pipe(fds, 4096, _O_BINARY) == -1) {
                g_set_error_literal(error, G_FILE_ERROR, g_file_error_from_errno(errno),
                                    "pipe() failed");
                return FALSE;
        }
        return TRUE;
}

/* GIOChannel-based fd watch. For CRT fd's (pipes) Win32 GIOChannel polls them;
 * for sockets callers should use g_io_channel_win32_new_socket. We use new_fd
 * which works for both in GLib >= 2.58 on Windows. */
struct _VteFDWatchData {
        GUnixFDSourceFunc func;
        gpointer data;
        gint fd;
        GDestroyNotify notify;
};

static gboolean
_vte_fd_watch_cb(GIOChannel *source, GIOCondition condition, gpointer user_data)
{
        struct _VteFDWatchData *d = (struct _VteFDWatchData *)user_data;
        /* On Win32 a socket GIOChannel has no POSIX fd; use the saved socket. */
        gint fd = d->fd;
        return d->func(fd, condition, d->data);
}

static void
_vte_fd_watch_destroy(gpointer user_data)
{
        struct _VteFDWatchData *d = (struct _VteFDWatchData *)user_data;
        if (d->notify)
                d->notify(d->data);
        g_free(d);
}

static inline guint
g_unix_fd_add_full(gint priority, gint fd, GIOCondition condition,
                   GUnixFDSourceFunc function, gpointer data,
                   GDestroyNotify notify)
{
        GIOChannel *channel = g_io_channel_win32_new_socket((SOCKET)fd);
        struct _VteFDWatchData *d = g_new0(struct _VteFDWatchData, 1);
        d->func = function; d->data = data; d->fd = fd; d->notify = notify;
        guint id = g_io_add_watch_full(channel, priority, condition,
                                       _vte_fd_watch_cb, d, _vte_fd_watch_destroy);
        g_io_channel_unref(channel);
        return id;
}

#ifdef __cplusplus
}
#endif

#else  /* !_WIN32 */
#include <gio/gunixfdlist.h>
#endif

#endif /* VTE_COMPAT_GLIB_UNIX_H */
