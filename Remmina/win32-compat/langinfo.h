/*
 * langinfo.h compatibility stub.
 * Remmina only includes this header without calling nl_langinfo(), so a
 * UTF-8 CODESET constant is enough to preserve behavior.
 */
#ifndef REMMINA_COMPAT_LANGINFO_H
#define REMMINA_COMPAT_LANGINFO_H

#ifdef _WIN32

#define CODESET 0

static __inline char *nl_langinfo(int item)
{
	(void)item;
	return "UTF-8";
}

#endif /* _WIN32 */
#endif /* REMMINA_COMPAT_LANGINFO_H */
