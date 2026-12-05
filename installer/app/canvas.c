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

	float scale = stbtt_ScaleForMappingEmToPixels(&font->info, px4 / 4.0f);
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

/* Walks the string up to end by glyphs; c == NULL means measure only. Width in
  * grid units. Each character comes from the first font in the fallback
  * chain that has it; one that none has is drawn as '?'. */
static float layout_run(canvas_t *c, const font_t *font, const char *text, const char *end, float x,
                        float baseline, float size, color_t color)
{
	if(!font->loaded) return 0;

	const float px = c ? size * c->scale : size;
	float pen = 0;
	const font_t *previous_font = NULL;
	int previous = 0;

	while(text < end && *text)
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

		const float scale = stbtt_ScaleForMappingEmToPixels(&from->info, size);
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

static float layout_line(canvas_t *c, const font_t *font, const char *text, float x, float baseline,
                         float size, color_t color)
{
	return layout_run(c, font, text, text + strlen(text), x, baseline, size, color);
}

int text_width(const font_t *font, const char *utf8, float size)
{
	return (int)ceilf(layout_line(NULL, font, utf8, 0, 0, size, 0));
}

float text_advance(const font_t *font, const char *utf8, float size)
{
	return layout_line(NULL, font, utf8, 0, 0, size, 0);
}

int draw_text(canvas_t *c, const font_t *font, const char *utf8, float x, float baseline, float size, color_t color)
{
	return (int)ceilf(layout_line(c, font, utf8, x, baseline, size, color));
}

float line_baseline(const font_t *font, float size, float line_box)
{
	if(!font->loaded) return line_box * 0.8f;

	int ascent, descent, gap;
	stbtt_GetFontVMetrics(&font->info, &ascent, &descent, &gap);
	const float em = stbtt_ScaleForMappingEmToPixels(&font->info, size);
	return (line_box - (ascent - descent) * em) / 2 + ascent * em;
}

float ink_middle(const font_t *font, uint32_t codepoint, float size)
{
	int x0, y0, x1, y1;
	if(!font->loaded || !stbtt_GetCodepointBox(&font->info, (int)codepoint, &x0, &y0, &x1, &y1)) return 0;
	return (y0 + y1) / 2.0f * stbtt_ScaleForMappingEmToPixels(&font->info, size);
}

static int at_break(const char *p)
{
	return *p == ' ' || at_zwsp(p);
}

/* One line, from start to end of the source, with the marked bytes in their color. */
static void draw_marked_run(canvas_t *c, const font_t *font, const char *start, const char *end, float x,
                            float baseline, float size, color_t color, const char *mark, const char *mark_end,
                            color_t mark_color)
{
	if(mark == NULL || mark_end <= start || mark >= end)
	{
		layout_run(c, font, start, end, x, baseline, size, color);
		return;
	}
	const char *from = mark > start ? mark : start, *to = mark_end < end ? mark_end : end;
	float pen = layout_run(c, font, start, from, x, baseline, size, color);
	pen += layout_run(c, font, from, to, x + pen, baseline, size, mark_color);
	layout_run(c, font, to, end, x + pen, baseline, size, color);
}

float draw_paragraph_marked(canvas_t *c, const font_t *font, const char *utf8, float x, float baseline,
                            float max_width, float size, float line_height, color_t color,
                            const char *mark, int mark_length, color_t mark_color)
{
	/* A line is a stretch of the source from its first word to the end of its
	  * last: the spaces inside it are drawn, U+200B is not (layout_run). */
	const char *start = NULL, *end = NULL, *p = utf8;
	const char *mark_end = mark ? mark + mark_length : NULL;

	while(*p)
	{
		while(*p && at_break(p)) p += *p == ' ' ? 1 : 3;
		if(!*p) break;

		const char *word_end = p;
		while(*word_end && !at_break(word_end)) word_end++;

		if(start && layout_run(NULL, font, start, word_end, 0, 0, size, 0) > max_width)
		{
			draw_marked_run(c, font, start, end, x, baseline, size, color, mark, mark_end, mark_color);
			baseline += line_height;
			start = NULL;
		}
		if(!start) start = p;
		end = word_end;
		p = word_end;
	}
	if(start) draw_marked_run(c, font, start, end, x, baseline, size, color, mark, mark_end, mark_color);
	return baseline;
}

float draw_paragraph(canvas_t *c, const font_t *font, const char *utf8, float x, float baseline,
                     float max_width, float size, float line_height, color_t color)
{
	return draw_paragraph_marked(c, font, utf8, x, baseline, max_width, size, line_height, color, NULL, 0, 0);
}

/* ---------- buttons ---------- */

void draw_button(canvas_t *c, int button, float x, float top, float size, color_t color)
{
	/* The marks are drawn on a 22-unit square, as in the mock-up's SVG. */
	const float k = size / 22, stroke = 2.4f * k;
	float p[49 * 2];
	int n = 0;

	switch(button)
	{
		case BUTTON_CROSS:
		{
			float one[] = { x + 4 * k, top + 4 * k, x + 18 * k, top + 18 * k };
			float two[] = { x + 18 * k, top + 4 * k, x + 4 * k, top + 18 * k };
			stroke_path(c, one, 2, stroke, color);
			stroke_path(c, two, 2, stroke, color);
			return;
		}
		case BUTTON_CIRCLE:
			for(n = 0; n <= 48; n++)
			{
				p[n * 2] = x + 11 * k + 8 * k * cosf(6.2831853f * n / 48);
				p[n * 2 + 1] = top + 11 * k + 8 * k * sinf(6.2831853f * n / 48);
			}
			break;
		case BUTTON_TRIANGLE:
		{
			float t[] = { x + 11 * k, top + 3 * k, x + 19.5f * k, top + 18 * k, x + 2.5f * k, top + 18 * k,
			              x + 11 * k, top + 3 * k };
			memcpy(p, t, sizeof(t));
			n = 4;
			break;
		}
		default:
		{
			float q[] = { x + 3.5f * k, top + 3.5f * k, x + 18.5f * k, top + 3.5f * k, x + 18.5f * k, top + 18.5f * k,
			              x + 3.5f * k, top + 18.5f * k, x + 3.5f * k, top + 3.5f * k };
			memcpy(p, q, sizeof(q));
			n = 5;
			break;
		}
	}
	stroke_path(c, p, n, stroke, color);
}

/* ---------- QR ---------- */

/* The white margin and the corner radius of the plate, in grid units. */
#define QR_PADDING 14
#define QR_RADIUS  16

int draw_qr(canvas_t *c, const char *text, float x, float y, float size)
{
	static uint8_t qr[qrcodegen_BUFFER_LEN_MAX];
	static uint8_t scratch[qrcodegen_BUFFER_LEN_MAX];

	if(!qrcodegen_encodeText(text, scratch, qr, qrcodegen_Ecc_MEDIUM, qrcodegen_VERSION_MIN,
	                         qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true))
		return 0;

	const int modules = qrcodegen_getSize(qr);
	const int pixels = px_len(c, size);
	/* Whole pixels per module keep the code sharp; what is left over widens the margin. */
	int module = px_len(c, size - 2 * QR_PADDING) / modules;
	if(module < 1) module = 1;
	const int drawn = module * modules;
	const int ox = px_x(c, x), oy = px_y(c, y);
	const int offset = (pixels - drawn) / 2;

	round_pixels(c, ox, oy, pixels, pixels, QR_RADIUS * c->scale, 0xFFFFFF);
	for(int row = 0; row < modules; row++)
		for(int col = 0; col < modules; col++)
			if(qrcodegen_getModule(qr, col, row))
				blend_pixels(c, ox + offset + col * module, oy + offset + row * module,
				             ox + offset + (col + 1) * module, oy + offset + (row + 1) * module, 0x000000, 255);
	return 1;
}

/* ---------- shapes ---------- */

#define SHAPE_MAX_POINTS 1024
#define SHAPE_MAX_RINGS  16
#define SHAPE_SUBROWS    4       /* samples per pixel row, for the antialiasing */
#define CURVE_STEPS      16

/* A number of an SVG path: an optional sign, digits, a fraction. */
static const char *path_number(const char *p, float *out)
{
	float value = 0, sign = 1, place = 0.1f;
	int digits = 0;

	while(*p == ' ' || *p == ',' || *p == '\n' || *p == '\t') p++;
	if(*p == '-' || *p == '+') sign = *p++ == '-' ? -1 : 1;
	for(; *p >= '0' && *p <= '9'; p++, digits++) value = value * 10 + (*p - '0');
	if(*p == '.')
		for(p++; *p >= '0' && *p <= '9'; p++, digits++, place *= 0.1f) value += (*p - '0') * place;
	*out = sign * value;
	return digits ? p : NULL;
}

void fill_svg_path(canvas_t *c, const char *path, float x, float y, float scale, color_t color)
{
	static float xy[SHAPE_MAX_POINTS * 2];
	int ends[SHAPE_MAX_RINGS], rings = 0, n = 0;
	float cx = 0, cy = 0;
	char command = 0;
	const char *p = path;

	/* Flatten the path into closed rings of screen pixels. */
	while(*p)
	{
		while(*p == ' ' || *p == ',' || *p == '\n' || *p == '\t') p++;
		if(!*p) break;
		if((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) command = *p++;
		if(command == 'Z' || command == 'z')
		{
			command = 0;
			continue;
		}

		float v[6];
		const int need = command == 'C' ? 6 : command == 'M' || command == 'L' ? 2 : 0;
		const char *q = p;
		for(int i = 0; i < need && q; i++) q = path_number(q, &v[i]);
		if(!need || !q) break;  /* a command this parser does not know */
		p = q;

		if(command == 'M')
		{
			if(n > 0 && rings < SHAPE_MAX_RINGS) ends[rings++] = n;
			command = 'L';  /* pairs after a moveto are linetos */
		}
		if(command == 'C')
		{
			for(int step = 1; step <= CURVE_STEPS && n < SHAPE_MAX_POINTS; step++, n++)
			{
				const float t = (float)step / CURVE_STEPS, u = 1 - t;
				const float a = u * u * u, b = 3 * u * u * t, d = 3 * u * t * t, e = t * t * t;
				xy[n * 2] = a * cx + b * v[0] + d * v[2] + e * v[4];
				xy[n * 2 + 1] = a * cy + b * v[1] + d * v[3] + e * v[5];
			}
			cx = v[4];
			cy = v[5];
		}
		else if(n < SHAPE_MAX_POINTS)
		{
			xy[n * 2] = cx = v[0];
			xy[n * 2 + 1] = cy = v[1];
			n++;
		}
	}
	if(n > 0 && rings < SHAPE_MAX_RINGS) ends[rings++] = n;
	if(n < 3) return;

	float top = 1e9f, bottom = -1e9f, left = 1e9f, right = -1e9f;
	for(int i = 0; i < n; i++)
	{
		xy[i * 2] = c->left + (x + xy[i * 2] * scale) * c->scale;
		xy[i * 2 + 1] = c->top + (y + xy[i * 2 + 1] * scale) * c->scale;
		left = fminf(left, xy[i * 2]);
		right = fmaxf(right, xy[i * 2]);
		top = fminf(top, xy[i * 2 + 1]);
		bottom = fmaxf(bottom, xy[i * 2 + 1]);
	}

	const int x0 = (int)fmaxf(floorf(left), 0), x1 = (int)fminf(ceilf(right), (float)c->width);
	const int y0 = (int)fmaxf(floorf(top), 0), y1 = (int)fminf(ceilf(bottom), (float)c->height);
	if(x1 <= x0 || y1 <= y0) return;

	float *cover = (float *)malloc(sizeof(float) * (size_t)(x1 - x0 + 1));
	if(cover == NULL) return;

	/* Even-odd scanlines, a few per pixel row; a span's ends cover their pixels in part. */
	for(int py = y0; py < y1; py++)
	{
		memset(cover, 0, sizeof(float) * (size_t)(x1 - x0 + 1));
		for(int sub = 0; sub < SHAPE_SUBROWS; sub++)
		{
			const float sy = py + (sub + 0.5f) / SHAPE_SUBROWS;
			float cross[64];
			int crossings = 0;

			for(int ring = 0, first = 0; ring < rings; first = ends[ring++])
				for(int i = first; i < ends[ring]; i++)
				{
					const int j = i + 1 < ends[ring] ? i + 1 : first;
					const float ax = xy[i * 2], ay = xy[i * 2 + 1], bx = xy[j * 2], by = xy[j * 2 + 1];
					if(((ay <= sy && by > sy) || (by <= sy && ay > sy)) && crossings < 64)
						cross[crossings++] = ax + (sy - ay) * (bx - ax) / (by - ay);
				}

			for(int i = 1; i < crossings; i++)
				for(int j = i; j > 0 && cross[j - 1] > cross[j]; j--)
				{
					const float t = cross[j];
					cross[j] = cross[j - 1];
					cross[j - 1] = t;
				}

			for(int i = 0; i + 1 < crossings; i += 2)
			{
				const float a = fmaxf(cross[i], (float)x0), b = fminf(cross[i + 1], (float)x1);
				if(b <= a) continue;
				const int ia = (int)floorf(a), ib = (int)floorf(b);
				const float w = 1.0f / SHAPE_SUBROWS;
				if(ia == ib) { cover[ia - x0] += (b - a) * w; continue; }
				cover[ia - x0] += (ia + 1 - a) * w;
				for(int k = ia + 1; k < ib; k++) cover[k - x0] += w;
				if(ib < x1) cover[ib - x0] += (b - ib) * w;
			}
		}

		uint32_t *row = c->pixels + (long)py * c->stride;
		for(int px = x0; px < x1; px++)
		{
			const float k = cover[px - x0];
			if(k > 0) blend_pixel(&row[px], color, k >= 1 ? 255 : (int)(k * 255 + 0.5f));
		}
	}
	free(cover);
}
