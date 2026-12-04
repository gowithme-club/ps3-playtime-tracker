/* String primitives.
 *
 * There is no libc in the plugin: it is built with -nodefaultlibs, and everything usually taken
 * from <string.h> has to be our own. Moved into a separate header so as
 * not to depend on include order: almost everything else uses it.
 */

#ifndef GOWITHME_STR_H
#define GOWITHME_STR_H

#include <stddef.h>

static size_t gowithme_strlen(const char *s)
{
	const char *p = s;
	while(*p) p++;
	return (size_t)(p - s);
}

static int gowithme_strncmp(const char *a, const char *b, size_t n)
{
	for(size_t i = 0; i < n; i++)
	{
		if(a[i] != b[i]) return (int)((unsigned char)a[i] - (unsigned char)b[i]);
		if(!a[i]) break;
	}
	return 0;
}

static int gowithme_strcmp(const char *a, const char *b)
{
	while(*a && *a == *b) { a++; b++; }
	return (int)((unsigned char)*a - (unsigned char)*b);
}

static void gowithme_copy_str(char *dst, size_t dst_size, const char *src)
{
	size_t i = 0;
	for(; i + 1 < dst_size && src[i]; i++) dst[i] = src[i];
	dst[i] = 0;
}

/* Removes from the end of the string a UTF-8 character cut off by the buffer boundary: a game
 * title and a profile name are cut by bytes, while Cyrillic and CJK characters take
 * two or three. Half a character is a broken string in JSON and garbage in a notification.
 * end points at the terminator; returns the new end of the string. */
static char *gowithme_utf8_trim(char *s, char *end)
{
	char *p = end;
	int tail = 0;

	/* Continuation bytes (10xxxxxx) at the end: no more than three. */
	while(p > s && tail < 3 && ((unsigned char)p[-1] & 0xC0) == 0x80) { p--; tail++; }

	/* Nothing before them: they never had a character start. */
	if(p == s)
	{
		if(tail) *s = 0;
		return tail ? s : end;
	}

	unsigned char lead = (unsigned char)p[-1];
	int need = (lead & 0xE0) == 0xC0 ? 1 :
	           (lead & 0xF0) == 0xE0 ? 2 :
	           (lead & 0xF8) == 0xF0 ? 3 : -1;

	if(need < 0)
	{
		/* ASCII: the continuations after it belong to nobody. We do not touch the rest. */
		if(lead < 0x80 && tail) { *p = 0; return p; }
		return end;
	}

	if(tail == need) return end; /* the last character is whole */

	p[-1] = 0;
	return p - 1;
}

#endif /* GOWITHME_STR_H */
