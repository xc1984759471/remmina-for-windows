/*
 * gio/gdesktopappinfo.h compatibility stub for Windows.
 *
 * GTK on Windows has no GDesktopAppInfo backend. Remmina uses it only in
 * remmina_main_on_action_application_default() to register MIME defaults
 * via a .desktop file, an operation that is meaningless on Windows.
 * Returning NULL makes that function exit early and skip the action.
 */
#ifndef REMMINA_COMPAT_GIO_GDESKTOPAPPINFO_H
#define REMMINA_COMPAT_GIO_GDESKTOPAPPINFO_H

#ifdef _WIN32

#include <glib-object.h>
#include <gio/gio.h>

#define G_TYPE_DESKTOP_APP_INFO (g_desktop_app_info_get_type())

typedef struct _GDesktopAppInfo GDesktopAppInfo;

static inline GType g_desktop_app_info_get_type(void)
{
	static GType type = 0;
	if (type == 0)
		type = g_type_register_static(G_TYPE_OBJECT, "GDesktopAppInfo",
		                              &(GTypeInfo){0}, 0);
	return type;
}

static inline GDesktopAppInfo *g_desktop_app_info_new(const char *desktop_id)
{
	(void)desktop_id;
	return NULL;
}

#define G_DESKTOP_APP_INFO(obj) \
	(G_TYPE_CHECK_INSTANCE_CAST((obj), G_TYPE_DESKTOP_APP_INFO, GDesktopAppInfo))

#endif /* _WIN32 */
#endif /* REMMINA_COMPAT_GIO_GDESKTOPAPPINFO_H */
