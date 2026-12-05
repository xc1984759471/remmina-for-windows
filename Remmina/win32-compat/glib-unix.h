/*
 * glib-unix.h compatibility stub for Windows.
 *
 * Implements g_unix_signal_add() on top of the Win32 console control
 * handler. When Ctrl+C / Ctrl+Break / window-close occurs, the corresponding
 * GSourceFunc is dispatched on the GLib main loop via g_idle_add(), which
 * preserves the semantics Remmina relies on (its SIGINT/SIGTERM callback
 * calls g_application_quit()).
 */
#ifndef REMMINA_COMPAT_GLIB_UNIX_H
#define REMMINA_COMPAT_GLIB_UNIX_H

#ifdef _WIN32

#include <windows.h>
#include <glib.h>
#include <signal.h>

typedef struct _RemminaSignalSource {
	GSourceFunc handler;
	gpointer data;
	int signum;
} RemminaSignalSource;

/* Static slots: Remmina only registers SIGINT and SIGTERM once each. */
static RemminaSignalSource remmina_signal_slots[2];
static int remmina_signal_slot_count = 0;
static gboolean remmina_console_handler_installed = FALSE;

static gboolean remmina_dispatch_signal(gpointer data)
{
	RemminaSignalSource *slot = (RemminaSignalSource *)data;
	if (slot && slot->handler)
		return slot->handler(slot->data);
	return G_SOURCE_REMOVE;
}

static BOOL WINAPI remmina_console_ctrl_handler(DWORD ctrl_type)
{
	int i;

	switch (ctrl_type) {
	case CTRL_C_EVENT:
	case CTRL_BREAK_EVENT:
	case CTRL_CLOSE_EVENT:
	case CTRL_LOGOFF_EVENT:
	case CTRL_SHUTDOWN_EVENT:
		for (i = 0; i < remmina_signal_slot_count; i++)
			g_idle_add(remmina_dispatch_signal, &remmina_signal_slots[i]);
		return TRUE;
	default:
		return FALSE;
	}
}

static inline guint g_unix_signal_add(int signum, GSourceFunc handler, gpointer data)
{
	if (!remmina_console_handler_installed) {
		SetConsoleCtrlHandler(remmina_console_ctrl_handler, TRUE);
		remmina_console_handler_installed = TRUE;
	}
	if (remmina_signal_slot_count < 2) {
		RemminaSignalSource *slot = &remmina_signal_slots[remmina_signal_slot_count++];
		slot->handler = handler;
		slot->data = data;
		slot->signum = signum;
		return 1; /* a non-zero source id */
	}
	return 0;
}

#endif /* _WIN32 */
#endif /* REMMINA_COMPAT_GLIB_UNIX_H */
