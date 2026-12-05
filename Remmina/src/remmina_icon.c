/*
 * Remmina - The GTK+ Remote Desktop Client
 * Copyright (C) 2010 Vic Lee
 * Copyright (C) 2014-2015 Antenore Gatta, Fabio Castelli, Giovanni Panozzo
 * Copyright (C) 2016-2023 Antenore Gatta, Giovanni Panozzo
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA  02110-1301, USA.
 *
 *  In addition, as a special exception, the copyright holders give
 *  permission to link the code of portions of this program with the
 *  OpenSSL library under certain conditions as described in each
 *  individual source file, and distribute linked combinations
 *  including the two.
 *  You must obey the GNU General Public License in all respects
 *  for all of the code used other than OpenSSL. *  If you modify
 *  file(s) with this exception, you may extend this exception to your
 *  version of the file(s), but you are not obligated to do so. *  If you
 *  do not wish to do so, delete this exception statement from your
 *  version. *  If you delete this exception statement from all source
 *  files in the program, then also delete it here.
 *
 */

#include "config.h"

#include <glib/gi18n.h>

#include "remmina_icon.h"

#ifdef HAVE_LIBAPPINDICATOR
#  ifdef HAVE_AYATANA_LIBAPPINDICATOR
#    include <libayatana-appindicator/app-indicator.h>
#  else
#    include <libappindicator/app-indicator.h>
#  endif
#include "remmina_widget_pool.h"
#include "remmina_pref.h"
#include "remmina_exec.h"
#ifdef HAVE_LIBAVAHI_CLIENT
#include "remmina_avahi.h"
#endif
#include "remmina_applet_menu_item.h"
#include "remmina_applet_menu.h"
#include "rcw.h"
#include "remmina_log.h"
#include "remmina/remmina_trace_calls.h"
#include "remmina_sysinfo.h"

typedef struct _RemminaIcon {
	AppIndicator *	icon;
	gboolean	indicator_connected;
	gboolean	indicator_was_connected;
#ifdef HAVE_LIBAVAHI_CLIENT
	RemminaAvahi *	avahi;
#endif
	guint32		popup_time;
	gchar *		autostart_file;
} RemminaIcon;

static RemminaIcon remmina_icon =
{ 0 };

void remmina_icon_destroy(void)
{
	TRACE_CALL(__func__);
	remmina_icon.indicator_was_connected = FALSE;
	if (remmina_icon.icon) {
		app_indicator_set_status(remmina_icon.icon, APP_INDICATOR_STATUS_PASSIVE);
		remmina_icon.icon = NULL;
	}
#ifdef HAVE_LIBAVAHI_CLIENT
	if (remmina_icon.avahi) {
		remmina_avahi_free(remmina_icon.avahi);
		remmina_icon.avahi = NULL;
	}
#endif
	if (remmina_icon.autostart_file) {
		g_free(remmina_icon.autostart_file);
		remmina_icon.autostart_file = NULL;
	}
}

static void remmina_icon_main(void)
{
	TRACE_CALL(__func__);
	remmina_exec_command(REMMINA_COMMAND_MAIN, NULL);
}

static void remmina_icon_preferences(void)
{
	TRACE_CALL(__func__);
	remmina_exec_command(REMMINA_COMMAND_PREF, "2");
}

static void remmina_icon_about(void)
{
	TRACE_CALL(__func__);
	remmina_exec_command(REMMINA_COMMAND_ABOUT, NULL);
}

#ifdef HAVE_LIBAVAHI_CLIENT
static void remmina_icon_enable_avahi(GtkCheckMenuItem *checkmenuitem, gpointer data)
{
	TRACE_CALL(__func__);
	if (!remmina_icon.avahi)
		return;

	if (gtk_check_menu_item_get_active(checkmenuitem)) {
		remmina_pref.applet_enable_avahi = TRUE;
		if (!remmina_icon.avahi->started)
			remmina_avahi_start(remmina_icon.avahi);
	} else {
		remmina_pref.applet_enable_avahi = FALSE;
		remmina_avahi_stop(remmina_icon.avahi);
	}
	remmina_pref_save();
}
#endif

static void remmina_icon_populate_additional_menu_item(GtkWidget *menu)
{
	TRACE_CALL(__func__);
	GtkWidget *menuitem;


#ifdef HAVE_LIBAVAHI_CLIENT

	menuitem = gtk_separator_menu_item_new();
	gtk_widget_show(menuitem);
	gtk_menu_shell_prepend(GTK_MENU_SHELL(menu), menuitem);

	menuitem = gtk_check_menu_item_new_with_label(_("Enable Service Discovery"));
	if (remmina_pref.applet_enable_avahi)
		gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(menuitem), TRUE);
	gtk_widget_show(menuitem);
	g_signal_connect(G_OBJECT(menuitem), "toggled", G_CALLBACK(remmina_icon_enable_avahi), NULL);
	gtk_menu_shell_prepend(GTK_MENU_SHELL(menu), menuitem);


#endif

	menuitem = gtk_separator_menu_item_new();
	gtk_widget_show(menuitem);
	gtk_menu_shell_prepend(GTK_MENU_SHELL(menu), menuitem);

	menuitem = gtk_menu_item_new_with_mnemonic(_("_Quit"));
	gtk_widget_show(menuitem);
	gtk_menu_shell_prepend(GTK_MENU_SHELL(menu), menuitem);
	g_signal_connect(G_OBJECT(menuitem), "activate", G_CALLBACK(remmina_exec_exitremmina_one_confirm), NULL);

	menuitem = gtk_menu_item_new_with_mnemonic(_("_About"));
	gtk_widget_show(menuitem);
	gtk_menu_shell_prepend(GTK_MENU_SHELL(menu), menuitem);
	g_signal_connect(G_OBJECT(menuitem), "activate", G_CALLBACK(remmina_icon_about), NULL);

	menuitem = gtk_menu_item_new_with_mnemonic(_("_Preferences"));
	gtk_widget_show(menuitem);
	gtk_menu_shell_prepend(GTK_MENU_SHELL(menu), menuitem);
	g_signal_connect(G_OBJECT(menuitem), "activate", G_CALLBACK(remmina_icon_preferences), NULL);

	menuitem = gtk_menu_item_new_with_label(_("Open Main Window"));
	gtk_widget_show(menuitem);
	gtk_menu_shell_prepend(GTK_MENU_SHELL(menu), menuitem);
	g_signal_connect(G_OBJECT(menuitem), "activate", G_CALLBACK(remmina_icon_main), NULL);


}

static void remmina_icon_on_launch_item(RemminaAppletMenu *menu, RemminaAppletMenuItem *menuitem, gpointer data)
{
	TRACE_CALL(__func__);
	gchar *s;

	switch (menuitem->item_type) {
	case REMMINA_APPLET_MENU_ITEM_NEW:
		remmina_exec_command(REMMINA_COMMAND_NEW, NULL);
		break;
	case REMMINA_APPLET_MENU_ITEM_FILE:
		remmina_exec_command(REMMINA_COMMAND_CONNECT, menuitem->filename);
		break;
	case REMMINA_APPLET_MENU_ITEM_DISCOVERED:
		s = g_strdup_printf("%s,%s", menuitem->protocol, menuitem->name);
		remmina_exec_command(REMMINA_COMMAND_NEW, s);
		g_free(s);
		break;
	}
}

static void remmina_icon_on_edit_item(RemminaAppletMenu *menu, RemminaAppletMenuItem *menuitem, gpointer data)
{
	TRACE_CALL(__func__);
	gchar *s;

	switch (menuitem->item_type) {
	case REMMINA_APPLET_MENU_ITEM_NEW:
		remmina_exec_command(REMMINA_COMMAND_NEW, NULL);
		break;
	case REMMINA_APPLET_MENU_ITEM_FILE:
		remmina_exec_command(REMMINA_COMMAND_EDIT, menuitem->filename);
		break;
	case REMMINA_APPLET_MENU_ITEM_DISCOVERED:
		s = g_strdup_printf("%s,%s", menuitem->protocol, menuitem->name);
		remmina_exec_command(REMMINA_COMMAND_NEW, s);
		g_free(s);
		break;
	}
}

static void remmina_icon_populate_extra_menu_item(GtkWidget *menu)
{
	TRACE_CALL(__func__);
	GtkWidget *menuitem;
	gboolean new_ontop;

	new_ontop = remmina_pref.applet_new_ontop;

#ifdef HAVE_LIBAVAHI_CLIENT
	GHashTableIter iter;
	gchar *tmp;
	/* Iterate all discovered services from Avahi */
	if (remmina_icon.avahi) {
		g_hash_table_iter_init(&iter, remmina_icon.avahi->discovered_services);
		while (g_hash_table_iter_next(&iter, NULL, (gpointer *)&tmp)) {
			menuitem = remmina_applet_menu_item_new(REMMINA_APPLET_MENU_ITEM_DISCOVERED, tmp);
			gtk_widget_show(menuitem);
			remmina_applet_menu_add_item(REMMINA_APPLET_MENU(menu), REMMINA_APPLET_MENU_ITEM(menuitem));
		}
	}
#endif

	/* New Connection */
	menuitem = remmina_applet_menu_item_new(REMMINA_APPLET_MENU_ITEM_NEW);
	gtk_widget_show(menuitem);
	remmina_applet_menu_register_item(REMMINA_APPLET_MENU(menu), REMMINA_APPLET_MENU_ITEM(menuitem));
	if (new_ontop)
		gtk_menu_shell_prepend(GTK_MENU_SHELL(menu), menuitem);
	else
		gtk_menu_shell_append(GTK_MENU_SHELL(menu), menuitem);

	g_signal_connect(G_OBJECT(menu), "launch-item", G_CALLBACK(remmina_icon_on_launch_item), NULL);
	g_signal_connect(G_OBJECT(menu), "edit-item", G_CALLBACK(remmina_icon_on_edit_item), NULL);
}

void
remmina_icon_populate_menu(void)
{
	TRACE_CALL(__func__);
	GtkWidget *menu;
	GtkWidget *menuitem;

	if (remmina_icon.icon && !remmina_pref.disable_tray_icon) {
		menu = remmina_applet_menu_new();
		app_indicator_set_menu(remmina_icon.icon, GTK_MENU(menu));

		remmina_applet_menu_set_hide_count(REMMINA_APPLET_MENU(menu), remmina_pref.applet_hide_count);
		remmina_applet_menu_populate(REMMINA_APPLET_MENU(menu));
		

		menuitem = gtk_separator_menu_item_new();
		gtk_widget_show(menuitem);
		gtk_menu_shell_append(GTK_MENU_SHELL(menu), menuitem);

		remmina_icon_populate_additional_menu_item(menu);
		remmina_icon_populate_extra_menu_item(menu);
	}
}

static void remmina_icon_save_autostart_file(GKeyFile *gkeyfile)
{
	TRACE_CALL(__func__);
	gchar *content;
	gsize length;

	content = g_key_file_to_data(gkeyfile, &length, NULL);
	if (remmina_icon.autostart_file != NULL) {
		g_file_set_contents(remmina_icon.autostart_file, content, length, NULL);
	}
	else {
		REMMINA_WARNING("Cannot save remmina icon autostart file. Uncheck Preferences -> Applet -> No Tray Icon to recreate it.");
	}
	g_free(content);
}

static void remmina_icon_create_autostart_file(void)
{
	TRACE_CALL(__func__);

	gchar *autostart_dir;
	autostart_dir = g_strdup_printf("%s/.config/autostart", g_get_home_dir());

	// If autostart file already exists, ensure TryExec is present for non-Flatpak installs and return
	// If not, check if the autostart directory exists
	if (g_file_test(remmina_icon.autostart_file, G_FILE_TEST_EXISTS)) {
		if (!getenv("FLATPAK_ID")) {
			GKeyFile *gkeyfile = g_key_file_new();
			if (g_key_file_load_from_file(gkeyfile, remmina_icon.autostart_file, G_KEY_FILE_NONE, NULL)) {
				g_autofree gchar *try_exec = g_key_file_get_string(gkeyfile, "Desktop Entry", "TryExec", NULL);
				if (try_exec == NULL || try_exec[0] == '\0') {
					g_key_file_set_string(gkeyfile, "Desktop Entry", "TryExec", "remmina");
					remmina_icon_save_autostart_file(gkeyfile);
				}
			}
			g_key_file_free(gkeyfile);
		}
		g_free(autostart_dir);
		return;
	}
	else if (!g_file_test(autostart_dir, G_FILE_TEST_IS_DIR)) {
		gint result = g_mkdir_with_parents(autostart_dir, 0755);
		if (result != 0) {
			REMMINA_WARNING("Unable to create autostart directory and autostart file.");
			g_free(autostart_dir);
			return;
		}
	}

	GKeyFile *gkeyfile;

	gkeyfile = g_key_file_new();
	g_key_file_set_string(gkeyfile, "Desktop Entry", "Version", "1.0");
	// TRANSLATORS: Applet name as per the Freedesktop Desktop entry specification https://specifications.freedesktop.org/desktop-entry-spec/latest/
	g_key_file_set_string(gkeyfile, "Desktop Entry", "Name", _("Remmina Applet"));
	// TRANSLATORS: Applet comment/description as per the Freedesktop Desktop entry specification https://specifications.freedesktop.org/desktop-entry-spec/latest/
	g_key_file_set_string(gkeyfile, "Desktop Entry", "Comment", _("Connect to remote desktops through the applet menu"));
	g_key_file_set_string(gkeyfile, "Desktop Entry", "Icon", REMMINA_CLASS_ID);
	if (getenv("FLATPAK_ID")){
		g_key_file_set_string(gkeyfile, "Desktop Entry", "Exec", "flatpak run org.remmina.Remmina -i");
	}
	else {
		g_key_file_set_string(gkeyfile, "Desktop Entry", "TryExec", "remmina");
		g_key_file_set_string(gkeyfile, "Desktop Entry", "Exec", "remmina -i");
	}
	g_key_file_set_boolean(gkeyfile, "Desktop Entry", "Terminal", FALSE);
	g_key_file_set_string(gkeyfile, "Desktop Entry", "Type", "Application");
	g_key_file_set_boolean(gkeyfile, "Desktop Entry", "Hidden", FALSE);
	remmina_icon_save_autostart_file(gkeyfile);
	g_key_file_free(gkeyfile);
	g_free(autostart_dir);
}

/**
 * Determine whenever the Remmina icon is available.
 * Return TRUE if a remmina_icon (status indicator/systray menu) is
 * available and shown to the user, so the user can continue
 * its work without the remmina main window.
 * @return TRUE if the Remmina icon is available.
 */
gboolean remmina_icon_is_available(void)
{
	TRACE_CALL(__func__);

	if (!remmina_icon.icon)
		return FALSE;
	if (remmina_pref.disable_tray_icon)
		return FALSE;

	if (remmina_icon.indicator_connected == FALSE) {
		REMMINA_DEBUG("Indicator is not connected to panel, thus it cannot be displayed.");
		return FALSE;
	} else {
		REMMINA_DEBUG("Indicator is connected to panel, thus it can be displayed.");
		return TRUE;
	}
	/** Special treatment under GNOME Shell
	 * Remmina > v1.4.18 won't be shipped in distributions with GNOME Shell <= 3.18
	 * therefore checking the the GNOME Shell version is useless.
	 * We just return TRUE
	 */
	return TRUE;
}

/* Panel hosts can disappear while the screen is locked. Once the tray has
 * worked, keep the application alive so it can register again on unlock.
 * Do not change is_available(): callers needing current visibility still
 * need to know when the panel is disconnected. */
gboolean remmina_icon_should_keep_running(void)
{
	return remmina_icon.icon && !remmina_pref.disable_tray_icon &&
	       (remmina_icon.indicator_connected || remmina_icon.indicator_was_connected);
}

static void
remmina_icon_connection_changed_cb(AppIndicator *indicator, gboolean connected, gpointer data)
{
	TRACE_CALL(__func__);
	REMMINA_DEBUG("Indicator connection changed to: %d", connected);
	remmina_icon.indicator_connected = connected;
	if (connected)
		remmina_icon.indicator_was_connected = TRUE;
}

void remmina_icon_init(void)
{
	TRACE_CALL(__func__);

	gchar remmina_panel[29];
	gboolean sni_supported;

	g_stpcpy(remmina_panel, "org.remmina.Remmina-status");

	/* Print on stdout the availability of appindicators on DBUS */
	sni_supported = remmina_sysinfo_is_appindicator_available();

	g_autofree gchar *wmnameu = remmina_sysinfo_get_wm_name();
	g_autofree gchar *wmname = g_ascii_strdown(wmnameu, -1);
	//TRANSLATORS: These are Linux desktop components to show icons in the system tray, after the “ there's the Desktop Name (like GNOME).
	g_autofree gchar *msg = g_strconcat(
		_("StatusNotifier/Appindicator support in “"),
		wmname,
		"”:",
		NULL);

	if (sni_supported) {
		//TRANSLATORS: %s is a placeholder for "StatusNotifier/Appindicator suppor in “DESKTOP NAME”: "
		REMMINA_INFO(_("%s your desktop does support it"), msg);
		//TRANSLATORS: %s is a placeholder for "StatusNotifier/Appindicator suppor in “DESKTOP NAME”: "
		REMMINA_INFO(_("%s and Remmina has built-in (compiled) support for libappindicator."), msg);
	} else {
		//TRANSLATORS: %s is a placeholder for "StatusNotifier/Appindicator suppor in “DESKTOP NAME”: "
		REMMINA_INFO(_("%s not supported natively by your Desktop Environment. libappindicator will try to fallback to GtkStatusIcon/xembed"), msg);

		if (g_strrstr(wmname, "mate") != NULL)
			//TRANSLATORS: %s is a placeholder for "StatusNotifier/Appindicator suppor in “DESKTOP NAME”: "
			REMMINA_INFO(_("%s You may need to install, and use XApp Status Applet"), msg);
		if (g_strrstr(wmname, "kde") != NULL)
			//TRANSLATORS: %s is a placeholder for "StatusNotifier/Appindicator suppor in “DESKTOP NAME”: "
			REMMINA_INFO(_("%s You may need to install, and use KStatusNotifierItem"), msg);
		if (g_strrstr(wmname, "plasma") != NULL)
			//TRANSLATORS: %s is a placeholder for "StatusNotifier/Appindicator suppor in “DESKTOP NAME”: "
			REMMINA_INFO(_("%s You may need to install, and use XEmbed SNI Proxy"), msg);
		if (g_strrstr(wmname, "gnome") != NULL)
			//TRANSLATORS: %s is a placeholder for "StatusNotifier/Appindicator suppor in “DESKTOP NAME”: "
			REMMINA_INFO(_("%s You may need to install, and use Gnome Shell Extension Appindicator"), msg);
	}

	if (!remmina_icon.icon && !remmina_pref.disable_tray_icon) {
		remmina_icon.icon = app_indicator_new("remmina-icon", remmina_panel, APP_INDICATOR_CATEGORY_APPLICATION_STATUS);
		app_indicator_set_status(remmina_icon.icon, APP_INDICATOR_STATUS_ACTIVE);
		app_indicator_set_title(remmina_icon.icon, "Remmina");
		remmina_icon_populate_menu();
	} else if (remmina_icon.icon) {
		app_indicator_set_status(remmina_icon.icon, remmina_pref.disable_tray_icon ?
					 APP_INDICATOR_STATUS_PASSIVE : APP_INDICATOR_STATUS_ACTIVE);
		/* With libappindicator we can also change the icon on the fly */
		app_indicator_set_icon(remmina_icon.icon, remmina_panel);
	}
	
	if (g_getenv("SNAP") != NULL) {
		gchar *snap_icons_path = g_strdup_printf("%s/usr/share/icons", g_getenv("SNAP"));
		app_indicator_set_icon_theme_path(remmina_icon.icon, snap_icons_path);
		g_free(snap_icons_path);
	}
	remmina_icon.indicator_connected = TRUE;
#ifdef HAVE_LIBAVAHI_CLIENT
	if (!remmina_icon.avahi)
		remmina_icon.avahi = remmina_avahi_new();
	if (remmina_icon.avahi) {
		if (remmina_pref.applet_enable_avahi) {
			if (!remmina_icon.avahi->started)
				remmina_avahi_start(remmina_icon.avahi);
		} else {
			remmina_avahi_stop(remmina_icon.avahi);
		}
	}
#endif
	if (!remmina_icon.autostart_file && !remmina_pref.disable_tray_icon) {
		remmina_icon.autostart_file = g_strdup_printf("%s/.config/autostart/remmina-applet.desktop", g_get_home_dir());
		remmina_icon_create_autostart_file();
	}
	// "connected" property means a visible indicator, otherwise could be hidden. or fall back to GtkStatusIcon
	if (remmina_icon.icon && sni_supported) {
		g_signal_connect(G_OBJECT(remmina_icon.icon), "connection-changed", G_CALLBACK(remmina_icon_connection_changed_cb), NULL);
	}
}

gboolean remmina_icon_is_autostart(void)
{
	TRACE_CALL(__func__);
	GKeyFile *gkeyfile;
	gboolean b;

	gkeyfile = g_key_file_new();

	if (remmina_icon.autostart_file != NULL) {
		g_key_file_load_from_file(gkeyfile, remmina_icon.autostart_file, G_KEY_FILE_NONE, NULL);
	}
	else {
		REMMINA_WARNING("Cannot load remmina icon autostart file. Uncheck Preferences -> Applet -> No Tray Icon to recreate it.");
	}

	b = !g_key_file_get_boolean(gkeyfile, "Desktop Entry", "Hidden", NULL);
	g_key_file_free(gkeyfile);
	return b;
}

void remmina_icon_set_autostart(gboolean autostart)
{
	TRACE_CALL(__func__);
	GKeyFile *gkeyfile;
	gboolean b;

	if (remmina_icon.autostart_file != NULL) {
		gkeyfile = g_key_file_new();
		g_key_file_load_from_file(gkeyfile, remmina_icon.autostart_file, G_KEY_FILE_NONE, NULL);
		b = !g_key_file_get_boolean(gkeyfile, "Desktop Entry", "Hidden", NULL);
		if (b != autostart) {
			g_key_file_set_boolean(gkeyfile, "Desktop Entry", "Hidden", !autostart);
			/* Refresh it in case translation is updated */
			// TRANSLATORS: Applet Name as per the Freedesktop Desktop entry specification https://specifications.freedesktop.org/desktop-entry-spec/latest/
			g_key_file_set_string(gkeyfile, "Desktop Entry", "Name", _("Remmina Applet"));
			// TRANSLATORS: Applet comment/description as per the Freedesktop Desktop entry specification https://specifications.freedesktop.org/desktop-entry-spec/latest/
			g_key_file_set_string(gkeyfile, "Desktop Entry", "Comment", _("Connect to remote desktops through the applet menu"));
			if (!getenv("FLATPAK_ID")) {
				g_key_file_set_string(gkeyfile, "Desktop Entry", "TryExec", "remmina");
			}
			remmina_icon_save_autostart_file(gkeyfile);
		}
		g_key_file_free(gkeyfile);
	}
	else {
		REMMINA_WARNING("Cannot load remmina icon autostart file. Uncheck Preferences -> Applet -> No Tray Icon to recreate it.");
	}
}

#else /* !HAVE_LIBAPPINDICATOR */

/*
 * Windows has no D-Bus / StatusNotifier, so libappindicator cannot be used.
 * GTK3's GtkStatusIcon uses the native Win32 Shell_NotifyIcon API on Windows,
 * which gives a real taskbar notification-area (systray) icon with the same
 * behaviour as the Linux appindicator path.
 */
#include "remmina_pref.h"
#include "remmina_exec.h"
#include "remmina_applet_menu_item.h"
#include "remmina_applet_menu.h"
#include "remmina_file.h"
#include "remmina_file_manager.h"
#include "remmina_log.h"
#include "remmina/remmina_trace_calls.h"
#ifdef GDK_WINDOWING_WIN32
#include <gdk/gdkwin32.h>
#include <windows.h>
#endif

/* The tray icon is a plain GtkStatusIcon. The menu is rebuilt on demand so
 * it always reflects the current connection profiles. */
static GtkStatusIcon *win_systray = NULL;

static void remmina_icon_main(void);

#ifdef GDK_WINDOWING_WIN32
/*
 * Windows native tray context menu.
 *
 * GTK3's GtkStatusIcon displays the icon fine, but its gtk_menu_popup()
 * pointer grab is unreliable on Win32: the menu either lands off-screen or
 * is dismissed the instant it appears, so the user sees "nothing".  We keep
 * GtkStatusIcon for the icon, but pop a *native* Win32 menu instead.
 *
 * A native TrackPopupMenu needs a real HWND it can own. GtkStatusIcon does
 * not expose its internal window, so we create one small hidden helper
 * window, make it foreground, and use it as the menu owner. Using
 * TPM_RETURNCMD means the selection comes back synchronously and we do not
 * depend on any GTK grab or WM_COMMAND routing.
 */

/* Menu command IDs (kept >= 100 so they never clash with GTK's own ids). */
enum {
	REMMINA_TRAY_CMD_NEW = 100,
	REMMINA_TRAY_CMD_MAIN,
	REMMINA_TRAY_CMD_PREF,
	REMMINA_TRAY_CMD_ABOUT,
	REMMINA_TRAY_CMD_QUIT,
	REMMINA_TRAY_CMD_FILE = 1000
};

static HWND win32_menu_hwnd = NULL;
static WNDCLASSW win32_menu_wc;

static LRESULT CALLBACK
remmina_icon_win32_menu_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	if (msg == WM_NULL)
		return 0;
	return DefWindowProcW(hwnd, msg, wparam, lparam);
}

/* Create (once) a hidden top-level HWND to own the native popup menu. */
static HWND
remmina_icon_win32_get_menu_hwnd(void)
{
	if (win32_menu_hwnd)
		return win32_menu_hwnd;

	memset(&win32_menu_wc, 0, sizeof(win32_menu_wc));
	win32_menu_wc.lpfnWndProc = remmina_icon_win32_menu_wndproc;
	win32_menu_wc.hInstance = GetModuleHandleW(NULL);
	win32_menu_wc.lpszClassName = L"RemminaTrayMenuHelper";
	if (!RegisterClassW(&win32_menu_wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
		return NULL;

	/* A message-only window cannot become foreground, which would make
	 * TrackPopupMenu dismiss instantly. Use a real (off-screen) top-level
	 * window so SetForegroundWindow is effective for the menu grab. */
	win32_menu_hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, L"RemminaTrayMenuHelper",
	                                  L"", WS_POPUP, -100, -100, 1, 1,
	                                  NULL, NULL, GetModuleHandleW(NULL), NULL);
	if (win32_menu_hwnd)
		REMMINA_DEBUG("Created Win32 tray menu helper window");
	return win32_menu_hwnd;
}

/* Resolve a menu command ID to an action. Connection items carry their
 * .remmina filename in the global list built when the menu was populated. */
static void
remmina_icon_win32_dispatch_cmd(UINT cmd)
{
	extern GList *win32_tray_menu_files;

	if (cmd >= REMMINA_TRAY_CMD_FILE) {
		guint idx = cmd - REMMINA_TRAY_CMD_FILE;
		GList *l = g_list_nth(win32_tray_menu_files, idx);
		if (l && l->data) {
			gchar *filename = g_strdup((const gchar *)l->data);
			REMMINA_INFO("Tray menu: connect to %s", filename);
			remmina_exec_command(REMMINA_COMMAND_CONNECT, filename);
			g_free(filename);
		}
		return;
	}

	switch (cmd) {
	case REMMINA_TRAY_CMD_NEW:
		remmina_exec_command(REMMINA_COMMAND_NEW, NULL);
		break;
	case REMMINA_TRAY_CMD_MAIN:
		remmina_icon_main();
		break;
	case REMMINA_TRAY_CMD_PREF:
		remmina_exec_command(REMMINA_COMMAND_PREF, "2");
		break;
	case REMMINA_TRAY_CMD_ABOUT:
		remmina_exec_command(REMMINA_COMMAND_ABOUT, NULL);
		break;
	case REMMINA_TRAY_CMD_QUIT:
		remmina_exec_exitremmina_one_confirm();
		break;
	default:
		break;
	}
}

/* Build + show a native Win32 popup menu under the cursor. */
static void
remmina_icon_win32_show_native_menu(void)
{
	HMENU hmenu;
	POINT pt;
	UINT cmd;
	HWND hwnd;
	guint i;
	extern GList *win32_tray_menu_files;

	hwnd = remmina_icon_win32_get_menu_hwnd();
	if (!hwnd) {
		REMMINA_WARNING("Cannot create Win32 tray menu helper window");
		return;
	}

	hmenu = CreatePopupMenu();
	if (!hmenu)
		return;

	/* Connection profiles (reuse the shared file list populated below). */
	for (i = 0; i < g_list_length(win32_tray_menu_files); i++) {
		GList *l = g_list_nth(win32_tray_menu_files, i);
		const gchar *filename = (const gchar *)(l ? l->data : NULL);
		const gchar *basename;
		gchar *label;
		gunichar2 *wlabel;

		if (!filename)
			continue;
		basename = g_path_get_basename(filename);
		label = g_strdup(basename);
		/* Strip the .remmina suffix for a clean label. */
		if (g_str_has_suffix(label, ".remmina"))
			label[strlen(label) - strlen(".remmina")] = '\0';
		wlabel = g_utf8_to_utf16(label, -1, NULL, NULL, NULL);
		if (wlabel) {
			AppendMenuW(hmenu, MF_STRING, REMMINA_TRAY_CMD_FILE + i, (LPCWSTR)wlabel);
			g_free(wlabel);
		}
		g_free(label);
		g_free((gchar *)basename);
	}

	AppendMenuW(hmenu, MF_SEPARATOR, 0, NULL);
	AppendMenuW(hmenu, MF_STRING, REMMINA_TRAY_CMD_NEW, L"New Connection");
	AppendMenuW(hmenu, MF_SEPARATOR, 0, NULL);
	AppendMenuW(hmenu, MF_STRING, REMMINA_TRAY_CMD_MAIN, L"Open Main Window");
	AppendMenuW(hmenu, MF_STRING, REMMINA_TRAY_CMD_PREF, L"Preferences");
	AppendMenuW(hmenu, MF_STRING, REMMINA_TRAY_CMD_ABOUT, L"About");
	AppendMenuW(hmenu, MF_SEPARATOR, 0, NULL);
	AppendMenuW(hmenu, MF_STRING, REMMINA_TRAY_CMD_QUIT, L"Quit");

	REMMINA_DEBUG("Showing NATIVE Win32 tray menu (%d items)",
	              g_list_length(win32_tray_menu_files) + 6);

	/* Classic Windows tray-menu sequence. The helper window must be visible
	 * for SetForegroundWindow to succeed; show it off-screen so the user
	 * never sees it, bring it to front, pop the native menu under the
	 * cursor, then hide it again. The trailing WM_NULL lets the menu
	 * release its modal grab cleanly. */
	GetCursorPos(&pt);
	ShowWindow(hwnd, SW_SHOWNOACTIVATE);
	SetForegroundWindow(hwnd);
	cmd = TrackPopupMenu(hmenu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
	                     pt.x, pt.y, 0, hwnd, NULL);
	PostMessage(hwnd, WM_NULL, 0, 0);
	ShowWindow(hwnd, SW_HIDE);
	DestroyMenu(hmenu);

	REMMINA_DEBUG("Tray menu selection cmd=%u", cmd);
	if (cmd != 0)
		remmina_icon_win32_dispatch_cmd(cmd);
}
#endif

static void remmina_icon_main(void)
{
	TRACE_CALL(__func__);
	remmina_exec_command(REMMINA_COMMAND_MAIN, NULL);
}

static void remmina_icon_preferences(void)
{
	TRACE_CALL(__func__);
	remmina_exec_command(REMMINA_COMMAND_PREF, "2");
}

static void remmina_icon_about(void)
{
	TRACE_CALL(__func__);
	remmina_exec_command(REMMINA_COMMAND_ABOUT, NULL);
}

static void remmina_icon_on_launch_item(RemminaAppletMenu *menu, RemminaAppletMenuItem *menuitem, gpointer data)
{
	TRACE_CALL(__func__);
	gchar *s;

	switch (menuitem->item_type) {
	case REMMINA_APPLET_MENU_ITEM_NEW:
		remmina_exec_command(REMMINA_COMMAND_NEW, NULL);
		break;
	case REMMINA_APPLET_MENU_ITEM_FILE:
		remmina_exec_command(REMMINA_COMMAND_CONNECT, menuitem->filename);
		break;
	case REMMINA_APPLET_MENU_ITEM_DISCOVERED:
		s = g_strdup_printf("%s,%s", menuitem->protocol, menuitem->name);
		remmina_exec_command(REMMINA_COMMAND_NEW, s);
		g_free(s);
		break;
	}
}

static void remmina_icon_on_edit_item(RemminaAppletMenu *menu, RemminaAppletMenuItem *menuitem, gpointer data)
{
	TRACE_CALL(__func__);
	gchar *s;

	switch (menuitem->item_type) {
	case REMMINA_APPLET_MENU_ITEM_NEW:
		remmina_exec_command(REMMINA_COMMAND_NEW, NULL);
		break;
	case REMMINA_APPLET_MENU_ITEM_FILE:
		remmina_exec_command(REMMINA_COMMAND_EDIT, menuitem->filename);
		break;
	case REMMINA_APPLET_MENU_ITEM_DISCOVERED:
		s = g_strdup_printf("%s,%s", menuitem->protocol, menuitem->name);
		remmina_exec_command(REMMINA_COMMAND_NEW, s);
		g_free(s);
		break;
	}
}

/* Build the popup menu: connection profiles + static actions. Mirrors the
 * appindicator menu from the HAVE_LIBAPPINDICATOR branch above. */
static GtkWidget *
remmina_icon_build_win32_menu(void)
{
	GtkWidget *menu;
	GtkWidget *menuitem;

	menu = remmina_applet_menu_new();
	remmina_applet_menu_set_hide_count(REMMINA_APPLET_MENU(menu), remmina_pref.applet_hide_count);
	remmina_applet_menu_populate(REMMINA_APPLET_MENU(menu));

	menuitem = remmina_applet_menu_item_new(REMMINA_APPLET_MENU_ITEM_NEW);
	gtk_widget_show(menuitem);
	remmina_applet_menu_register_item(REMMINA_APPLET_MENU(menu), REMMINA_APPLET_MENU_ITEM(menuitem));
	if (remmina_pref.applet_new_ontop)
		gtk_menu_shell_prepend(GTK_MENU_SHELL(menu), menuitem);
	else
		gtk_menu_shell_append(GTK_MENU_SHELL(menu), menuitem);

	g_signal_connect(G_OBJECT(menu), "launch-item", G_CALLBACK(remmina_icon_on_launch_item), NULL);
	g_signal_connect(G_OBJECT(menu), "edit-item", G_CALLBACK(remmina_icon_on_edit_item), NULL);

	menuitem = gtk_separator_menu_item_new();
	gtk_widget_show(menuitem);
	gtk_menu_shell_append(GTK_MENU_SHELL(menu), menuitem);

	menuitem = gtk_menu_item_new_with_mnemonic(_("Open Main Window"));
	gtk_widget_show(menuitem);
	gtk_menu_shell_append(GTK_MENU_SHELL(menu), menuitem);
	g_signal_connect(G_OBJECT(menuitem), "activate", G_CALLBACK(remmina_icon_main), NULL);

	menuitem = gtk_menu_item_new_with_mnemonic(_("_Preferences"));
	gtk_widget_show(menuitem);
	gtk_menu_shell_append(GTK_MENU_SHELL(menu), menuitem);
	g_signal_connect(G_OBJECT(menuitem), "activate", G_CALLBACK(remmina_icon_preferences), NULL);

	menuitem = gtk_menu_item_new_with_mnemonic(_("_About"));
	gtk_widget_show(menuitem);
	gtk_menu_shell_append(GTK_MENU_SHELL(menu), menuitem);
	g_signal_connect(G_OBJECT(menuitem), "activate", G_CALLBACK(remmina_icon_about), NULL);

	menuitem = gtk_separator_menu_item_new();
	gtk_widget_show(menuitem);
	gtk_menu_shell_append(GTK_MENU_SHELL(menu), menuitem);

	menuitem = gtk_menu_item_new_with_mnemonic(_("_Quit"));
	gtk_widget_show(menuitem);
	gtk_menu_shell_append(GTK_MENU_SHELL(menu), menuitem);
	g_signal_connect(G_OBJECT(menuitem), "activate", G_CALLBACK(remmina_exec_exitremmina_one_confirm), NULL);

	return menu;
}

/* Debounce: on Windows a single right click can deliver both "popup-menu"
 * and "button-press-event". Remember the last popup (monotonic, microseconds)
 * so the menu is never shown twice for one physical click. */
static gint64 win_last_popup_us = 0;

/* Show the tray context menu. Use the classic gtk_menu_popup() with the
 * GtkStatusIcon position helper and the original button/activate_time:
 * gtk_menu_popup_at_pointer(menu, NULL) has no valid trigger event on the
 * Win32 status icon, so GTK cannot establish the grab and the menu either
 * lands in a wrong place or closes immediately. */

/* Populate the connection filename list used by the native Win32 menu. */
GList *win32_tray_menu_files = NULL;

static void
remmina_icon_win32_populate_files(void)
{
	GDir *dir;
	const gchar *name;
	gchar *data_dir;

	if (win32_tray_menu_files) {
		g_list_free_full(win32_tray_menu_files, g_free);
		win32_tray_menu_files = NULL;
	}

	data_dir = remmina_file_get_datadir();
	dir = g_dir_open(data_dir, 0, NULL);
	if (dir) {
		while ((name = g_dir_read_name(dir)) != NULL) {
			gchar *path;
			if (!g_str_has_suffix(name, ".remmina"))
				continue;
			path = g_build_filename(data_dir, name, NULL);
			win32_tray_menu_files = g_list_append(win32_tray_menu_files, path);
		}
		g_dir_close(dir);
	}
	g_free(data_dir);
}

static void
remmina_icon_win32_do_popup(GtkStatusIcon *icon, guint button, guint32 activate_time)
{
	gint64 now = g_get_monotonic_time();

	if (now - win_last_popup_us < 400000) {
		REMMINA_DEBUG("Tray popup suppressed (duplicate event, button=%u)", button);
		return;
	}
	win_last_popup_us = now;

	REMMINA_DEBUG("Showing tray popup menu (button=%u, time=%u)", button, activate_time);
#ifdef GDK_WINDOWING_WIN32
	remmina_icon_win32_populate_files();
	remmina_icon_win32_show_native_menu();
#else
	{
		GtkWidget *menu = remmina_icon_build_win32_menu();
		gtk_widget_show_all(menu);
		gtk_menu_popup(GTK_MENU(menu), NULL, NULL,
		               gtk_status_icon_position_menu, icon,
		               button, activate_time);
	}
#endif
}

/* GtkStatusIcon "activate": left click toggles the main window. Some Win32
 * GDK builds misroute a right click here as well, so detect button 3 from the
 * current event and show the menu in that case. */
static void
remmina_icon_win32_activate_cb(GtkStatusIcon *icon, gpointer data)
{
	GdkEvent *event;
	guint button = 0;
	guint32 time = 0;

	TRACE_CALL(__func__);
	event = gtk_get_current_event();
	if (event != NULL) {
		if (gdk_event_get_event_type(event) == GDK_BUTTON_PRESS)
			gdk_event_get_button(event, &button);
		time = gdk_event_get_time(event);
	}
	REMMINA_DEBUG("Tray activate signal (button=%u)", button);
	if (button == 3) {
		if (event != NULL)
			gdk_event_free(event);
		remmina_icon_win32_do_popup(icon, 3, time);
		return;
	}
	if (event != NULL)
		gdk_event_free(event);
	remmina_icon_main();
}

/* GtkStatusIcon "popup-menu": right click shows the tray menu. */
static void
remmina_icon_win32_popup_cb(GtkStatusIcon *icon, guint button, guint activate_time, gpointer data)
{
	TRACE_CALL(__func__);
	remmina_icon_win32_do_popup(icon, button, activate_time);
}

/* Fallback: some Win32 GDK builds never emit "popup-menu" and only deliver a
 * plain button-press-event. Handle right click here too; the debounce guard
 * prevents a second menu if "popup-menu" also fires. */
static gboolean
remmina_icon_win32_button_press_cb(GtkStatusIcon *icon, GdkEventButton *event, gpointer data)
{
	TRACE_CALL(__func__);
	if (event != NULL && event->button == 3 && event->type == GDK_BUTTON_PRESS) {
		REMMINA_DEBUG("Tray right-click via button-press-event");
		remmina_icon_win32_do_popup(icon, event->button, event->time);
		return TRUE;
	}
	return FALSE;
}

void remmina_icon_init(void)
{
	TRACE_CALL(__func__);

	if (win_systray)
		return;
	if (remmina_pref.disable_tray_icon) {
		REMMINA_DEBUG("Tray icon disabled by preference");
		return;
	}

	win_systray = gtk_status_icon_new_from_icon_name(REMMINA_CLASS_ID);
	if (!win_systray) {
		REMMINA_WARNING("Cannot create the notification area icon");
		return;
	}

	gtk_status_icon_set_tooltip_text(win_systray, "Remmina");
	gtk_status_icon_set_title(win_systray, "Remmina");
	g_signal_connect(G_OBJECT(win_systray), "activate", G_CALLBACK(remmina_icon_win32_activate_cb), NULL);
	g_signal_connect(G_OBJECT(win_systray), "popup-menu", G_CALLBACK(remmina_icon_win32_popup_cb), NULL);
	g_signal_connect(G_OBJECT(win_systray), "button-press-event", G_CALLBACK(remmina_icon_win32_button_press_cb), NULL);
	gtk_status_icon_set_visible(win_systray, TRUE);
	REMMINA_INFO("Windows notification area icon created (with right-click menu)");
}

void remmina_icon_destroy(void)
{
	TRACE_CALL(__func__);
	if (win_systray) {
		gtk_status_icon_set_visible(win_systray, FALSE);
		g_object_unref(win_systray);
		win_systray = NULL;
	}
}

gboolean remmina_icon_is_available(void)
{
	TRACE_CALL(__func__);
	return win_systray != NULL && !remmina_pref.disable_tray_icon;
}

gboolean remmina_icon_should_keep_running(void)
{
	/* Keep the process alive when the main window is closed so the tray icon
	 * remains usable, matching the Linux appindicator behaviour. */
	return win_systray != NULL && !remmina_pref.disable_tray_icon;
}

void remmina_icon_populate_menu(void)
{
	/* Menus are rebuilt each time the popup is shown, so nothing to cache. */
}

void remmina_icon_set_autostart(gboolean autostart)
{
	/* Not applicable on Windows; autostart is managed by the installer. */
}

gboolean remmina_icon_is_autostart(void)
{
	return FALSE;
}
#endif
