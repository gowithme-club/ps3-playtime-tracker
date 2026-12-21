/* Editing the plugin's config as text: one key's line replaced, every other
  * line kept. Pure strings, checked by tests/cfgedit_test.c; files.c reads and
  * writes the file. */

#ifndef CFGEDIT_H
#define CFGEDIT_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* Whether a config line sets key: "key = ...", spaces allowed around. */
static int cfg_is_key_line(const char *line, size_t len, const char *key)
{
	const size_t key_len = strlen(key);
	size_t i = 0;
	while(i < len && (line[i] == ' ' || line[i] == '\t')) i++;
	if(len - i < key_len || strncmp(line + i, key, key_len) != 0) return 0;
	for(i += key_len; i < len && (line[i] == ' ' || line[i] == '\t'); i++);
	return i < len && line[i] == '=';
}

/* Writes into out the config old (size bytes; NULL: there is none) with line
  * in place of every line that sets key. line is empty for none, otherwise it
  * ends with a line break. The token goes first; any other key right after the
  * token's line, or first where there is none: the plugin reads only the start
  * of the file. What is written always ends with a line break: that is how a
  * whole file is told from a cut one (plugin/config.h). Returns the length; 0:
  * nothing is left. */
static size_t cfg_edit(const char *old, size_t size, const char *key, const char *line,
                       char *out, size_t out_size)
{
	const int first = strcmp(key, "token") == 0;
	int placed = !line[0];
	size_t n = 0;

	if(first && !placed) { n = (size_t)snprintf(out, out_size, "%s", line); placed = 1; }

	for(size_t i = 0; old && i < size; )
	{
		size_t start = i;
		while(i < size && old[i] != '\n') i++;
		if(i < size) i++;

		size_t len = i - start;
		if(cfg_is_key_line(old + start, len, key)) continue;
		if(n + len + 2 >= out_size) break;
		memcpy(out + n, old + start, len);
		n += len;
		if(out[n - 1] != '\n') { out[n++] = '\r'; out[n++] = '\n'; }
		if(!placed && cfg_is_key_line(old + start, len, "token"))
		{
			n += (size_t)snprintf(out + n, out_size - n, "%s", line);
			placed = 1;
		}
	}

	if(!placed)
	{
		/* No token line: the line goes first. */
		const size_t length = strlen(line);
		if(n + length < out_size)
		{
			memmove(out + length, out, n);
			memcpy(out, line, length);
			n += length;
		}
	}

	return n;
}

#endif /* CFGEDIT_H */
