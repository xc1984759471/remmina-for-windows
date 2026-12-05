/*
 * wincred_plugin.c - Windows-native secret storage for Remmina.
 *
 * On Windows there is no D-Bus Secret Service / GNOME Keyring, so the
 * libsecret-based plugin can never initialize. This plugin implements the
 * same RemminaSecretPlugin interface using the Windows Credential Manager
 * (advapi32 CredWriteW/CredReadW/CredDeleteW). Credentials are encrypted at
 * rest by Windows DPAPI and are scoped to the current user account - the
 * native equivalent of the GNOME keyring on Linux.
 *
 * Each (profile path, key) pair maps to one CRED_TYPE_GENERIC credential.
 * The target name is "org.remmina.Password/<path>/<key>" and the password
 * bytes are stored in the credential blob as UTF-8.
 */

#include "config.h"
#include <windows.h>
#include <wincred.h>
#include <glib.h>
#include <glib/gi18n-lib.h>
#include <remmina/plugin.h>

#ifndef CRED_TYPE_GENERIC
#define CRED_TYPE_GENERIC 1
#endif

static RemminaPluginService *remmina_plugin_service = NULL;
#define REMMINA_PLUGIN_DEBUG(fmt, ...) remmina_plugin_service->_remmina_debug(__func__, fmt, ##__VA_ARGS__)

#define WINCRED_TARGET_PREFIX  "org.remmina.Password/"

/* Build the Credential Manager target name from a profile path and key.
 * The credential target is an opaque wide string, so no escaping is needed,
 * but the profile path must be canonical so store/get always map to the same
 * credential regardless of whether the path was built with native backslashes
 * or with the old mixed “C:\...\remmina/group_xxx.remmina” form. Without this
 * normalization, a password stored under one path form was not found on the
 * next launch when the path form differed. */
static gchar *
wincred_target_name(RemminaFile *remminafile, const gchar *key)
{
	const gchar *path;
	gchar *canonical, *normalized, *target;

	path = remmina_plugin_service->file_get_path(remminafile);
	if (!path)
		path = "";

	canonical = g_canonicalize_filename(path, NULL);
	normalized = g_strdelimit(g_strdup(canonical), "\\", '/');
	target = g_strdup_printf(WINCRED_TARGET_PREFIX "%s/%s",
	                         normalized, key ? key : "");

	g_free(normalized);
	g_free(canonical);
	return target;
}

static gboolean
wincred_init(RemminaSecretPlugin *plugin)
{
	/* Credential Manager is always available on supported Windows versions;
	 * no lazy service connection is needed. */
	return TRUE;
}

static gboolean
wincred_is_service_available(RemminaSecretPlugin *plugin)
{
	return TRUE;
}

static void
wincred_store_password(RemminaSecretPlugin *plugin, RemminaFile *remminafile,
                       const gchar *key, const gchar *password)
{
	CREDENTIALW cred;
	gchar *target;
	gunichar2 *target_w;
	gboolean ok;

	if (!password)
		return;

	target = wincred_target_name(remminafile, key);
	target_w = g_utf8_to_utf16(target, -1, NULL, NULL, NULL);
	g_free(target);
	if (!target_w)
		return;

	memset(&cred, 0, sizeof(cred));
	cred.Type = CRED_TYPE_GENERIC;
	cred.TargetName = target_w;
	cred.CredentialBlobSize = (DWORD)strlen(password);
	cred.CredentialBlob = (BYTE *)password;
	cred.Persist = CRED_PERSIST_LOCAL_MACHINE;

	ok = CredWriteW(&cred, 0);
	g_free(target_w);

	if (ok)
		REMMINA_PLUGIN_DEBUG("Password saved for key %s", key);
	else
		REMMINA_PLUGIN_DEBUG("Failed to save password for key %s (error %lu)",
		                     key, (unsigned long)GetLastError());
}

static gchar *
wincred_get_password(RemminaSecretPlugin *plugin, RemminaFile *remminafile,
                     const gchar *key)
{
	PCREDENTIALW cred = NULL;
	gchar *target;
	gunichar2 *target_w;
	gchar *password = NULL;

	target = wincred_target_name(remminafile, key);
	target_w = g_utf8_to_utf16(target, -1, NULL, NULL, NULL);
	g_free(target);
	if (!target_w)
		return NULL;

	if (CredReadW(target_w, CRED_TYPE_GENERIC, 0, &cred) && cred) {
		if (cred->CredentialBlob && cred->CredentialBlobSize > 0) {
			password = g_strndup((const gchar *)cred->CredentialBlob,
			                     cred->CredentialBlobSize);
		}
		CredFree(cred);
	}
	g_free(target_w);

	return password;
}

static void
wincred_delete_password(RemminaSecretPlugin *plugin, RemminaFile *remminafile,
                        const gchar *key)
{
	gchar *target;
	gunichar2 *target_w;

	target = wincred_target_name(remminafile, key);
	target_w = g_utf8_to_utf16(target, -1, NULL, NULL, NULL);
	g_free(target);
	if (!target_w)
		return;

	if (CredDeleteW(target_w, CRED_TYPE_GENERIC, 0))
		REMMINA_PLUGIN_DEBUG("Password deleted for key %s", key);
	else
		REMMINA_PLUGIN_DEBUG("Failed to delete password for key %s (error %lu)",
		                     key, (unsigned long)GetLastError());
	g_free(target_w);
}

static RemminaSecretPlugin remmina_plugin_wincred =
{ REMMINA_PLUGIN_TYPE_SECRET,
  "wincred",
  N_("Secure password storage in Windows Credential Manager"),
  NULL,
  VERSION,
  2000,
  wincred_init,
  wincred_is_service_available,
  wincred_store_password,
  wincred_get_password,
  wincred_delete_password
};

G_MODULE_EXPORT gboolean remmina_plugin_entry(RemminaPluginService *service);

gboolean
remmina_plugin_entry(RemminaPluginService *service)
{
	remmina_plugin_service = service;

	if (!service->register_plugin((RemminaPlugin *)&remmina_plugin_wincred))
		return FALSE;

	return TRUE;
}
