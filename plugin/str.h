/* Строковые примитивы.
 *
 * libc в плагине нет: он собирается с -nodefaultlibs, и всё, что обычно берут
 * из <string.h>, приходится иметь своё. Вынесено в отдельный заголовок, чтобы
 * не зависеть от порядка включений — им пользуются почти все остальные.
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

/* Убирает с конца строки символ UTF-8, оборванный границей буфера: название
 * игры и имя профиля режутся по байтам, а кириллица и иероглифы занимают
 * два-три. Половина символа в JSON — битая строка, в уведомлении — мусор.
 * end указывает на терминатор; возвращает новый конец строки. */
static char *gowithme_utf8_trim(char *s, char *end)
{
	char *p = end;
	int tail = 0;

	/* Байты продолжения (10xxxxxx) в хвосте — не больше трёх. */
	while(p > s && tail < 3 && ((unsigned char)p[-1] & 0xC0) == 0x80) { p--; tail++; }

	/* Перед ними ничего нет: начала символа у них не было. */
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
		/* ASCII: продолжения за ним ничьи. Остальное не трогаем. */
		if(lead < 0x80 && tail) { *p = 0; return p; }
		return end;
	}

	if(tail == need) return end; /* последний символ целый */

	p[-1] = 0;
	return p - 1;
}

#endif /* GOWITHME_STR_H */
