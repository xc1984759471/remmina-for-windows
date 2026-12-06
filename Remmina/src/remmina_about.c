/*
 * Remmina - The GTK+ Remote Desktop Client
 * Copyright (C) 2009-2011 Vic Lee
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
 * In addition, as a special exception, the copyright holders give
 * permission to link the code of portions of this program with the
 * OpenSSL library under certain conditions as described in each
 * individual source file, and distribute linked combinations
 * including the two.
 * You must obey the GNU General Public License in all respects
 * for all of the code used other than OpenSSL.
 * If you modify file(s) with this exception, you may extend this exception
 * to your version of the file(s), but you are not obligated to do so.
 * If you do not wish to do so, delete this exception statement from your
 * version.
 * If you delete this exception statement from all source
 * files in the program, then also delete it here.
 *
 */

#include <glib/gi18n.h>
#include "remmina_about.h"
#include "remmina_public.h"
#include "remmina/remmina_trace_calls.h"

/* GtkAboutDialog renders its "website" and "license" links as GtkLabel widgets
 * carrying Pango <a href="..."> markup, NOT as GtkLinkButton. Clicking such a
 * label emits GtkLabel::activate-link, whose default handler calls
 * gtk_show_uri_on_window() - on Windows that fails with "Failed to execute
 * helper program (Result too large)" and pops up a "Could not show link"
 * error dialog. Hook the label's activate-link signal and route the URL
 * through our Windows-safe ShellExecuteW helper instead. Returning TRUE stops
 * GTK's default handler (and thus the error dialog).
 *
 * GtkLabel::activate-link has n_params == 1 (const gchar *uri), so the callback
 * signature is (label, uri, user_data). GtkLinkButton::activate-link instead
 * has n_params == 0, so that case needs its own callback that reads the URI
 * back with gtk_link_button_get_uri(). */
static gboolean remmina_about_label_link_activated(GtkLabel *label, const gchar *uri, gpointer data)
{
	remmina_public_open_url(uri);
	return TRUE;
}

static gboolean remmina_about_button_link_activated(GtkLinkButton *button, gpointer data)
{
	remmina_public_open_url(gtk_link_button_get_uri(button));
	return TRUE;
}

static void remmina_about_hook_link_widgets(GtkWidget *widget, gpointer data)
{
	/* The two About-dialog links (website + license) are GtkLabel + markup. */
	if (GTK_IS_LABEL(widget)) {
		/* GtkAboutDialog pre-connects its own activate-link handler on these
		 * labels. That handler launches the URL via gtk_show_uri_on_window()
		 * AND returns TRUE, so a boolean-handled accumulator stops right
		 * there and any handler we connect afterwards never runs. Drop the
		 * pre-connected handlers first, then install ours. */
		g_signal_handlers_disconnect_matched(widget, G_SIGNAL_MATCH_ID,
						     g_signal_lookup("activate-link", GTK_TYPE_LABEL),
						     0, NULL, NULL, NULL);
		g_signal_connect(widget, "activate-link",
				 G_CALLBACK(remmina_about_label_link_activated), NULL);
	}
	/* Also cover GtkLinkButton in case a different GTK version uses one. */
	if (GTK_IS_LINK_BUTTON(widget)) {
		g_signal_handlers_disconnect_matched(widget, G_SIGNAL_MATCH_ID,
						     g_signal_lookup("activate-link", GTK_TYPE_LINK_BUTTON),
						     0, NULL, NULL, NULL);
		g_signal_connect(widget, "activate-link",
				 G_CALLBACK(remmina_about_button_link_activated), NULL);
	}
	if (GTK_IS_CONTAINER(widget)) {
		gtk_container_forall(GTK_CONTAINER(widget),
				     remmina_about_hook_link_widgets, NULL);
	}
}

/* Show the about dialog from the file ui/remmina_about.glade */
void remmina_about_open(GtkWindow *parent)
{
	TRACE_CALL(__func__);

	GtkBuilder *builder = remmina_public_gtk_builder_new_from_resource ("/org/remmina/Remmina/src/../data/ui/remmina_about.glade");
	GtkDialog *dialog = GTK_DIALOG(gtk_builder_get_object(builder, "dialog_remmina_about"));

	gtk_about_dialog_set_version(GTK_ABOUT_DIALOG(dialog), VERSION " (git " REMMINA_GIT_REVISION ")");
	// TRANSLATORS: translator-credits should be replaced with a formatted list of translators in your own language
	gtk_about_dialog_set_translator_credits(GTK_ABOUT_DIALOG(dialog), _("translator-credits"));

	/* Route the website + license links through our Windows-safe URL opener */
	remmina_about_hook_link_widgets(GTK_WIDGET(dialog), NULL);

	if (parent) {
		gtk_window_set_transient_for(GTK_WINDOW(dialog), parent);
		gtk_window_set_destroy_with_parent(GTK_WINDOW(dialog), TRUE);
	}

	g_signal_connect(dialog, "response", G_CALLBACK(gtk_widget_destroy), NULL);
	gtk_window_present(GTK_WINDOW(dialog));

	g_object_unref(G_OBJECT(builder));
}
