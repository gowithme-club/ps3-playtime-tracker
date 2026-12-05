/* Drawing for the installer: fills, circles, lines, images, text and QR codes, done by the
  * CPU into an X8R8G8B8 buffer.
 *
  * Screens are laid out on a 1280×720 grid, as in the Switch installer, and the
  * canvas maps it to its screen's pixels: at 1080p everything is one and a half times
  * larger, at SD smaller and centered. Text is rasterized at the real
  * size, so it is sharp on any of them.
 *
  * Nothing console-specific: the same file is built on a computer for screen
  * snapshots (preview.c).
 */

#ifndef GOWITHME_CANVAS_H
#define GOWITHME_CANVAS_H

#include <stdint.h>

#include "stb_truetype.h"

#define LAYOUT_WIDTH  1280
#define LAYOUT_HEIGHT 720

/* 0x00RRGGBB: this is how a pixel lies in the frame buffer. */
typedef uint32_t color_t;

typedef struct
{
	uint32_t *pixels;
	int width, height, stride;  /* in pixels */
	float scale;                /* pixels per unit of the 1280×720 grid */
	int left, top;              /* where the grid starts on screen */
} canvas_t;

typedef struct font
{
	stbtt_fontinfo info;
	int loaded;
	int id;                     /* tells fonts apart in the glyph cache */
	/* Where a character this font lacks is taken from: the Japanese, Korean or
	  * Chinese font under the Latin one. */
	const struct font *fallback;
} font_t;

/* An image from installer/assets: width and height as 32-bit little-endian words,
  * then RGBA. density is how many of its pixels fit in a grid unit. */
typedef struct
{
	const uint8_t *rgba;
	int width, height;
	float density;
} image_t;

/* Gamepad buttons: drawn with lines, they have no font of their own. */
enum { BUTTON_CROSS, BUTTON_CIRCLE, BUTTON_TRIANGLE, BUTTON_SQUARE };

/* A canvas for a width×height screen: the grid fits whole and centered. */
void canvas_fit(canvas_t *c, uint32_t *pixels, int width, int height, int stride);

int font_load(font_t *font, const unsigned char *data, int id);
int image_from(image_t *image, const uint8_t *data, unsigned long size, float density);

void fill_rect(canvas_t *c, float x, float y, float w, float h, color_t color);
void blend_rect(canvas_t *c, float x, float y, float w, float h, color_t color, int alpha);
void fill_round_rect(canvas_t *c, float x, float y, float w, float h, float radius, color_t color);
void fill_circle(canvas_t *c, float cx, float cy, float radius, color_t color);
void stroke_path(canvas_t *c, const float *xy, int count, float width, color_t color);
void draw_image(canvas_t *c, const image_t *image, float x, float y);

/* Width in grid units; draw_text returns the same. */
int text_width(const font_t *font, const char *utf8, float size);
int draw_text(canvas_t *c, const font_t *font, const char *utf8, float x, float baseline, float size, color_t color);
/* A paragraph wrapped to max_width at spaces and at U+200B, the zero-width space
  * Japanese and Chinese carry between phrases; returns the baseline of the last line. */
int draw_paragraph(canvas_t *c, const font_t *font, const char *utf8, float x, float baseline,
                   float max_width, float size, float line_height, color_t color);

/* A button icon as tall as a capital letter at font size size, its bottom on the
  * baseline; returns the width. */
int button_width(float size);
int draw_button(canvas_t *c, int button, float x, float baseline, float size, color_t color);

int draw_qr(canvas_t *c, const char *text, float x, float y, float size);

#endif /* GOWITHME_CANVAS_H */
