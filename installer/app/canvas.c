#include "canvas.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include "qrcodegen.h"

static int px_x(const canvas_t *c, float x) { return c->left + (int)floorf(x * c->scale + 0.5f); }
static int px_y(const canvas_t *c, float y) { return c->top + (int)floorf(y * c->scale + 0.5f); }
static int px_len(const canvas_t *c, float v) { return (int)floorf(v * c->scale + 0.5f); }

static void blend_pixel(uint32_t *pixel, color_t color, int alpha)
{
	if(alpha <= 0) return;
	if(alpha >= 255) { *pixel = color & 0xFFFFFFu; return; }

	uint32_t dst = *pixel, out = 0;
	for(int shift = 0; shift < 24; shift += 8)
	{
		uint32_t f = color >> shift & 0xFF, b = dst >> shift & 0xFF;
		out |= ((f * (uint32_t)alpha + b * (uint32_t)(255 - alpha) + 127) / 255) << shift;
	}
	*pixel = out;
}

void canvas_fit(canvas_t *c, uint32_t *pixels, int width, int height, int stride)
{
	float sx = (float)width / LAYOUT_WIDTH, sy = (float)height / LAYOUT_HEIGHT;

	c->pixels = pixels;
	c->width = width;
	c->height = height;
	c->stride = stride;
	c->scale = sx < sy ? sx : sy;
	c->left = (int)((width - LAYOUT_WIDTH * c->scale) / 2);
	c->top = (int)((height - LAYOUT_HEIGHT * c->scale) / 2);
}

int font_load(font_t *font, const unsigned char *data, int id)
{
	font->id = id;
	font->fallback = NULL;
	font->loaded = data != NULL && stbtt_InitFont(&font->info, data, stbtt_GetFontOffsetForIndex(data, 0)) != 0;
	return font->loaded;
}

int image_from(image_t *image, const uint8_t *data, unsigned long size, float density)
{
	image->rgba = NULL;
	image->width = image->height = 0;
	image->density = density;
	if(data == NULL || size < 8) return 0;

	int w = data[0] | data[1] << 8 | data[2] << 16;
	int h = data[4] | data[5] << 8 | data[6] << 16;
	if(size < 8 + (unsigned long)w * h * 4) return 0;

	image->rgba = data + 8;
	image->width = w;
	image->height = h;
	return 1;
}

/* ---------- fills ---------- */

static void blend_pixels(canvas_t *c, int x0, int y0, int x1, int y1, color_t color, int alpha)
{
	if(x0 < 0) x0 = 0;
	if(y0 < 0) y0 = 0;
	if(x1 > c->width) x1 = c->width;
	if(y1 > c->height) y1 = c->height;

	for(int y = y0; y < y1; y++)
	{
		uint32_t *row = c->pixels + (long)y * c->stride;
		for(int x = x0; x < x1; x++) blend_pixel(&row[x], color, alpha);
	}
}

void blend_rect(canvas_t *c, float x, float y, float w, float h, color_t color, int alpha)
{
	blend_pixels(c, px_x(c, x), px_y(c, y), px_x(c, x + w), px_y(c, y + h), color, alpha);
}

void fill_rect(canvas_t *c, float x, float y, float w, float h, color_t color)
{
	blend_rect(c, x, y, w, h, color, 255);
}

static void round_pixels(canvas_t *c, int x, int y, int w, int h, float radius, color_t color)
{
	for(int row = 0; row < h; row++)
	{
		int py = y + row;
		if(py < 0 || py >= c->height) continue;

		for(int col = 0; col < w; col++)
		{
			int px = x + col;
			if(px < 0 || px >= c->width) continue;

			/* How far the pixel went past the corner arc, antialiased to one pixel. */
			float dx = col < radius ? radius - col - 0.5f : col >= w - radius ? col - (w - radius) + 0.5f : 0;
			float dy = row < radius ? radius - row - 0.5f : row >= h - radius ? row - (h - radius) + 0.5f : 0;
			int alpha = 255;
			if(dx > 0 && dy > 0)
			{
				float edge = radius - sqrtf(dx * dx + dy * dy) + 0.5f;
				alpha = edge <= 0 ? 0 : edge >= 1 ? 255 : (int)(edge * 255);
			}
			blend_pixel(&c->pixels[(long)py * c->stride + px], color, alpha);
		}
	}
}

void fill_round_rect(canvas_t *c, float x, float y, float w, float h, float radius, color_t color)
{
	int x0 = px_x(c, x), y0 = px_y(c, y);
	round_pixels(c, x0, y0, px_x(c, x + w) - x0, px_y(c, y + h) - y0, radius * c->scale, color);
}

void fill_circle(canvas_t *c, float cx, float cy, float radius, color_t color)
{
	fill_round_rect(c, cx - radius, cy - radius, radius * 2, radius * 2, radius, color);
}

#define PATH_MAX_POINTS 64

void stroke_path(canvas_t *c, const float *xy, int count, float width, color_t color)
{
	float p[PATH_MAX_POINTS * 2];

	if(count < 2) return;
	if(count > PATH_MAX_POINTS) count = PATH_MAX_POINTS;

	for(int i = 0; i < count; i++)
	{
		p[i * 2] = c->left + xy[i * 2] * c->scale;
		p[i * 2 + 1] = c->top + xy[i * 2 + 1] * c->scale;
	}

	const float half = width * c->scale / 2;
	float left = p[0], right = p[0], top = p[1], bottom = p[1];
	for(int i = 1; i < count; i++)
	{
		left = fminf(left, p[i * 2]);
		right = fmaxf(right, p[i * 2]);
		top = fminf(top, p[i * 2 + 1]);
		bottom = fmaxf(bottom, p[i * 2 + 1]);
	}

	const int x0 = (int)fmaxf(floorf(left - half - 1), 0), y0 = (int)fmaxf(floorf(top - half - 1), 0);
	const int x1 = (int)fminf(ceilf(right + half + 1), (float)c->width);
	const int y1 = (int)fminf(ceilf(bottom + half + 1), (float)c->height);

	for(int py = y0; py < y1; py++)
	{
		for(int px = x0; px < x1; px++)
		{
			/* The nearest point of the whole path decides the pixel: where segments
			  * meet, it is blended once. */
			const float cx = px + 0.5f, cy = py + 0.5f;
			float nearest = 1e12f;
			for(int i = 0; i + 1 < count; i++)
			{
				const float ax = p[i * 2], ay = p[i * 2 + 1];
				const float dx = p[i * 2 + 2] - ax, dy = p[i * 2 + 3] - ay;
				const float length = dx * dx + dy * dy;
				float along = length > 0 ? ((cx - ax) * dx + (cy - ay) * dy) / length : 0;
				along = along < 0 ? 0 : along > 1 ? 1 : along;
				const float ex = cx - (ax + along * dx), ey = cy - (ay + along * dy);
				nearest = fminf(nearest, ex * ex + ey * ey);
			}
			const float edge = half - sqrtf(nearest) + 0.5f;
			blend_pixel(&c->pixels[(long)py * c->stride + px], color,
			            edge <= 0 ? 0 : edge >= 1 ? 255 : (int)(edge * 255));
		}
	}
}

/* ---------- images ---------- */

/* An image pixel with its opacity; outside the image, empty. */
static void image_texel(const image_t *image, int x, int y, float *rgba)
{
	if(x < 0 || y < 0 || x >= image->width || y >= image->height)
	{
		rgba[0] = rgba[1] = rgba[2] = rgba[3] = 0;
		return;
	}
	const uint8_t *s = image->rgba + ((long)y * image->width + x) * 4;
	float a = s[3] / 255.0f;
	rgba[0] = s[0] * a;
	rgba[1] = s[1] * a;
	rgba[2] = s[2] * a;
	rgba[3] = a;
}

void draw_image(canvas_t *c, const image_t *image, float x, float y)
{
	if(image->rgba == NULL) return;

	const float ratio = image->density / c->scale;   /* image pixels per screen pixel */
	const int ox = px_x(c, x), oy = px_y(c, y);
	const int w = (int)ceilf(image->width / ratio), h = (int)ceilf(image->height / ratio);

	for(int row = 0; row < h; row++)
	{
		int py = oy + row;
		if(py < 0 || py >= c->height) continue;

		for(int col = 0; col < w; col++)
		{
			int px = ox + col;
			if(px < 0 || px >= c->width) continue;

			/* Bilinear, on color multiplied by opacity: the edges of a mark
			  * do not darken from transparent neighbors. */
			float u = (col + 0.5f) * ratio - 0.5f, v = (row + 0.5f) * ratio - 0.5f;
			int iu = (int)floorf(u), iv = (int)floorf(v);
			float fu = u - iu, fv = v - iv;
			float a[4], b[4], d[4], e[4], out[4];
			image_texel(image, iu, iv, a);
			image_texel(image, iu + 1, iv, b);
			image_texel(image, iu, iv + 1, d);
			image_texel(image, iu + 1, iv + 1, e);
			for(int k = 0; k < 4; k++)
				out[k] = (a[k] * (1 - fu) + b[k] * fu) * (1 - fv) + (d[k] * (1 - fu) + e[k] * fu) * fv;
			if(out[3] <= 0.002f) continue;

			color_t color = (uint32_t)(out[0] / out[3] + 0.5f) << 16 |
			                (uint32_t)(out[1] / out[3] + 0.5f) << 8 |
			                (uint32_t)(out[2] / out[3] + 0.5f);
			blend_pixel(&c->pixels[(long)py * c->stride + px], color, (int)(out[3] * 255 + 0.5f));
		}
	}
}

/* ---------- text ---------- */

/* Rasterized glyphs: the screen is redrawn every second (the code
  * countdown), and rasterizing on the console is expensive. */
typedef struct
{
	const font_t *font;
	int glyph, px4;
	int w, h, x0, y0;
	unsigned char *bitmap;
} glyph_t;

#define GLYPH_SLOTS 1024
static glyph_t glyph_cache[GLYPH_SLOTS];

static const glyph_t *glyph_get(const font_t *font, int glyph, float px)
{
	const int px4 = (int)(px * 4 + 0.5f);
	unsigned slot = ((unsigned)font->id * 31u + (unsigned)glyph * 2654435761u + (unsigned)px4 * 40503u) % GLYPH_SLOTS;
	glyph_t *g = &glyph_cache[slot];

	if(g->font == font && g->glyph == glyph && g->px4 == px4) return g;

	free(g->bitmap);
	g->bitmap = NULL;
	g->font = font;
	g->glyph = glyph;
	g->px4 = px4;

	float scale = stbtt_ScaleForPixelHeight(&font->info, px4 / 4.0f);
	int x1, y1;
	stbtt_GetGlyphBitmapBox(&font->info, glyph, scale, scale, &g->x0, &g->y0, &x1, &y1);
	g->w = x1 - g->x0;
	g->h = y1 - g->y0;
	if(g->w > 0 && g->h > 0)
	{
		g->bitmap = (unsigned char *)malloc((size_t)g->w * g->h);
		if(g->bitmap) stbtt_MakeGlyphBitmap(&font->info, g->bitmap, g->w, g->h, g->w, scale, scale, glyph);
	}
	return g;
}

/* One letter from UTF-8; broken bytes come one at a time as U+FFFD. */
static uint32_t next_codepoint(const char **text)
{
	const unsigned char *s = (const unsigned char *)*text;
	unsigned char lead = *s++;
	int extra = lead < 0x80 ? 0 : lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : -1;

	if(extra < 0) { *text = (const char *)s; return 0xFFFD; }

	uint32_t value = extra ? lead & (0x3F >> extra) : lead;
	for(int i = 0; i < extra; i++)
	{
		if((*s & 0xC0) != 0x80) { *text = (const char *)s; return 0xFFFD; }
		value = value << 6 | (*s++ & 0x3F);
	}
	*text = (const char *)s;
	return value;
}

/* U+200B, the zero-width space: a place to break a line, never drawn. No
  * firmware font has a glyph for it. */
#define ZWSP 0x200B

static int at_zwsp(const char *p)
{
	return (unsigned char)p[0] == 0xE2 && (unsigned char)p[1] == 0x80 && (unsigned char)p[2] == 0x8B;
}

/* Walks the string by glyphs; c == NULL means measure only. Width in
  * grid units. Each character comes from the first font in the fallback
  * chain that has it; one that none has is drawn as '?'. */
static float layout_line(canvas_t *c, const font_t *font, const char *text, float x, float baseline,
                         float size, color_t color)
{
	if(!font->loaded) return 0;

	const float px = c ? size * c->scale : size;
	float pen = 0;
	const font_t *previous_font = NULL;
	int previous = 0;

	while(*text)
	{
		uint32_t codepoint = next_codepoint(&text);
		if(codepoint == ZWSP) continue;

		const font_t *from = font;
		int glyph = 0;
		for(const font_t *f = font; f && !glyph; f = f->fallback)
		{
			if(!f->loaded) continue;
			glyph = stbtt_FindGlyphIndex(&f->info, (int)codepoint);
			if(glyph) from = f;
		}
		if(glyph == 0) glyph = stbtt_FindGlyphIndex(&font->info, '?');

		const float scale = stbtt_ScaleForPixelHeight(&from->info, size);
		/* Kerning pairs exist only within one font. */
		if(previous && previous_font == from) pen += scale * stbtt_GetGlyphKernAdvance(&from->info, previous, glyph);

		if(c)
		{
			const glyph_t *g = glyph_get(from, glyph, px);
			if(g->bitmap)
			{
				const int left = px_x(c, x + pen) + g->x0, top = px_y(c, baseline) + g->y0;
				for(int row = 0; row < g->h; row++)
				{
					int py = top + row;
					if(py < 0 || py >= c->height) continue;
					uint32_t *line = c->pixels + (long)py * c->stride;
					const unsigned char *src = g->bitmap + row * g->w;
					for(int col = 0; col < g->w; col++)
					{
						int pxx = left + col;
						if(pxx >= 0 && pxx < c->width) blend_pixel(&line[pxx], color, src[col]);
					}
				}
			}
		}

		int advance = 0, bearing = 0;
		stbtt_GetGlyphHMetrics(&from->info, glyph, &advance, &bearing);
		pen += scale * advance;
		previous = glyph;
		previous_font = from;
	}
	return pen;
}

int text_width(const font_t *font, const char *utf8, float size)
{
	return (int)ceilf(layout_line(NULL, font, utf8, 0, 0, size, 0));
}

int draw_text(canvas_t *c, const font_t *font, const char *utf8, float x, float baseline, float size, color_t color)
{
	return (int)ceilf(layout_line(c, font, utf8, x, baseline, size, color));
}

int draw_paragraph(canvas_t *c, const font_t *font, const char *utf8, float x, float baseline,
                   float max_width, float size, float line_height, color_t color)
{
	char line[512], candidate[512];
	const char *p = utf8;
	/* What stood before this word: a space is kept inside a line, U+200B joins
	  * the phrases with nothing. */
	int spaced = 0;

	line[0] = 0;
	while(*p)
	{
		const char *end = p;
		while(*end && *end != ' ' && !at_zwsp(end)) end++;

		size_t word = (size_t)(end - p), have = strlen(line);
		if(word && have + word + 2 < sizeof(candidate))
		{
			memcpy(candidate, line, have);
			size_t at = have;
			if(have && spaced) candidate[at++] = ' ';
			memcpy(candidate + at, p, word);
			candidate[at + word] = 0;

			if(have && text_width(font, candidate, size) > max_width)
			{
				draw_text(c, font, line, x, baseline, size, color);
				baseline += line_height;
				memcpy(line, p, word);
				line[word] = 0;
			}
			else memcpy(line, candidate, at + word + 1);
		}
		if(*end) spaced = (!word && spaced) || *end == ' ';
		p = !*end ? end : *end == ' ' ? end + 1 : end + 3;
	}
	if(line[0]) draw_text(c, font, line, x, baseline, size, color);
	return (int)baseline;
}

/* ---------- buttons ---------- */

int button_width(float size)
{
	return (int)ceilf(size * 0.8f);
}

int draw_button(canvas_t *c, int button, float x, float baseline, float size, color_t color)
{
	const float d = size * 0.8f;                 /* side of the icon square */
	const float top = baseline - d + size * 0.04f;
	const float stroke = size * 0.09f > 2 ? size * 0.09f : 2;
	const float in = stroke / 2 + d * 0.04f;     /* so the line does not stick out of the square */
	float p[34 * 2];
	int n = 0;

	switch(button)
	{
		case BUTTON_CROSS:
		{
			const float a = d * 0.16f;
			float one[] = { x + a, top + a, x + d - a, top + d - a };
			float two[] = { x + d - a, top + a, x + a, top + d - a };
			stroke_path(c, one, 2, stroke, color);
			stroke_path(c, two, 2, stroke, color);
			return (int)ceilf(d);
		}
		case BUTTON_CIRCLE:
		{
			const float r = d / 2 - in;
			for(int i = 0; i <= 32; i++, n++)
			{
				p[n * 2] = x + d / 2 + r * cosf(6.2831853f * i / 32);
				p[n * 2 + 1] = top + d / 2 + r * sinf(6.2831853f * i / 32);
			}
			break;
		}
		case BUTTON_TRIANGLE:
		{
			const float h = (d - 2 * in) * 0.866f, y0 = top + (d - h) / 2;
			float t[] = { x + d / 2, y0, x + in, y0 + h, x + d - in, y0 + h, x + d / 2, y0 };
			memcpy(p, t, sizeof(t));
			n = 4;
			break;
		}
		default:
		{
			const float a = in + d * 0.06f;
			float s[] = { x + a, top + a, x + d - a, top + a, x + d - a, top + d - a, x + a, top + d - a, x + a, top + a };
			memcpy(p, s, sizeof(s));
			n = 5;
			break;
		}
	}
	stroke_path(c, p, n, stroke, color);
	return (int)ceilf(d);
}

/* ---------- QR ---------- */

int draw_qr(canvas_t *c, const char *text, float x, float y, float size)
{
	static uint8_t qr[qrcodegen_BUFFER_LEN_MAX];
	static uint8_t scratch[qrcodegen_BUFFER_LEN_MAX];

	if(!qrcodegen_encodeText(text, scratch, qr, qrcodegen_Ecc_MEDIUM, qrcodegen_VERSION_MIN,
	                         qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true))
		return 0;

	const int modules = qrcodegen_getSize(qr);
	const int quiet = 3;
	const int pixels = px_len(c, size);
	int module = pixels / (modules + quiet * 2);
	if(module < 1) module = 1;
	const int drawn = module * modules;
	const int ox = px_x(c, x), oy = px_y(c, y);
	const int offset = (pixels - drawn) / 2;

	round_pixels(c, ox, oy, pixels, pixels, pixels / 16.0f, 0xFFFFFF);
	for(int row = 0; row < modules; row++)
		for(int col = 0; col < modules; col++)
			if(qrcodegen_getModule(qr, col, row))
				blend_pixels(c, ox + offset + col * module, oy + offset + row * module,
				             ox + offset + (col + 1) * module, oy + offset + (row + 1) * module, 0x000000, 255);
	return 1;
}
