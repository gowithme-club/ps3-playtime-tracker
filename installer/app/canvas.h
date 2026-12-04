/* Рисование установщика: заливки, круги, линии, картинки, текст и QR-коды
 * процессором в буфер X8R8G8B8.
 *
 * Экраны раскладываются в сетке 1280×720, как у установщика для Switch, а
 * холст переводит её в пиксели своего экрана: на 1080p всё в полтора раза
 * крупнее, на SD — мельче и по центру. Текст растеризуется под настоящий
 * размер, поэтому чёткий на любом из них.
 *
 * Ничего консольного: тот же файл собирается на компьютере для снимков
 * экранов (preview.c).
 */

#ifndef GOWITHME_CANVAS_H
#define GOWITHME_CANVAS_H

#include <stdint.h>

#include "stb_truetype.h"

#define LAYOUT_WIDTH  1280
#define LAYOUT_HEIGHT 720

/* 0x00RRGGBB — так пиксель и лежит в кадровом буфере. */
typedef uint32_t color_t;

typedef struct
{
	uint32_t *pixels;
	int width, height, stride;  /* в пикселях */
	float scale;                /* пикселей на единицу сетки 1280×720 */
	int left, top;              /* где на экране начало сетки */
} canvas_t;

typedef struct
{
	stbtt_fontinfo info;
	int loaded;
	int id;                     /* различает шрифты в кэше глифов */
} font_t;

/* Картинка из installer/assets: ширина и высота 32-битными словами little
 * endian, затем RGBA. density — сколько её пикселей на единицу сетки. */
typedef struct
{
	const uint8_t *rgba;
	int width, height;
	float density;
} image_t;

/* Кнопки геймпада: рисуются линиями, своего шрифта у них нет. */
enum { BUTTON_CROSS, BUTTON_CIRCLE, BUTTON_TRIANGLE, BUTTON_SQUARE };

/* Холст для экрана width×height: сетка вписывается целиком и по центру. */
void canvas_fit(canvas_t *c, uint32_t *pixels, int width, int height, int stride);

int font_load(font_t *font, const unsigned char *data, int id);
int image_from(image_t *image, const uint8_t *data, unsigned long size, float density);

void fill_rect(canvas_t *c, float x, float y, float w, float h, color_t color);
void blend_rect(canvas_t *c, float x, float y, float w, float h, color_t color, int alpha);
void fill_round_rect(canvas_t *c, float x, float y, float w, float h, float radius, color_t color);
void fill_circle(canvas_t *c, float cx, float cy, float radius, color_t color);
void stroke_path(canvas_t *c, const float *xy, int count, float width, color_t color);
void draw_image(canvas_t *c, const image_t *image, float x, float y);

/* Ширина в единицах сетки; draw_text возвращает её же. */
int text_width(const font_t *font, const char *utf8, float size);
int draw_text(canvas_t *c, const font_t *font, const char *utf8, float x, float baseline, float size, color_t color);
/* Абзац по словам в ширину max_width; возвращает базовую линию последней строки. */
int draw_paragraph(canvas_t *c, const font_t *font, const char *utf8, float x, float baseline,
                   float max_width, float size, float line_height, color_t color);

/* Значок кнопки высотой с заглавную букву кегля size, низом на базовой
 * линии; возвращает ширину. */
int button_width(float size);
int draw_button(canvas_t *c, int button, float x, float baseline, float size, color_t color);

int draw_qr(canvas_t *c, const char *text, float x, float y, float size);

#endif /* GOWITHME_CANVAS_H */
