#include "screens.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "texts.h"

/* The site's dark theme (src/public/tokens.css in the server repository). */
#define BACKGROUND 0x16181Au
#define RAISED     0x2B2E31u
#define SURFACE    0x202225u
#define TEXT       0xF2F3F4u
#define MUTED      0x9A9EA3u
#define BRAND      0xC7F547u
#define DANGER     0xFF7B72u
/* line, #ffffff24: white at this opacity. */
#define LINE       0xFFFFFFu
#define LINE_ALPHA 0x24

/* The console screens' standard, shared with the PS5 and Switch trackers: a
  * 1280×720 grid (canvas.h scales it to the screen), five type sizes with their
  * CSS line heights, and spacing in steps of 8, 16, 24, 32 and 48. */
#define CODE_SIZE       100
#define DISPLAY_SIZE    60
#define TITLE_SIZE      44
#define BODY_SIZE       26
#define CAPTION_SIZE    22
#define CODE_LINE       1.0f
#define DISPLAY_LINE    1.05f
#define TITLE_LINE      1.15f
#define BODY_LINE       1.38f
#define CAPTION_LINE    1.4f

#define LEFT            96
#define RIGHT           (LAYOUT_WIDTH - 96)
#define HEADER_TOP      66
#define HEADER_HEIGHT   40
#define WORDMARK_HEIGHT 30
#define BODY_TOP        176
#define BODY_BOTTOM     (LAYOUT_HEIGHT - 104)
/* The footer: a 2-unit rule over 96 units, the actions centred in them. */
#define FOOTER_RULE     (LAYOUT_HEIGHT - 98)
#define FOOTER_MIDDLE   (LAYOUT_HEIGHT - 48)
#define COLUMN_GAP      48
#define TILE_MIN        150
#define LEAD_MAX        720
/* One size for every code: the three on Help fit in a row with their captions,
  * and a phone reads the pairing one from the sofa. */
#define QR_SIZE         200
#define QR_SIDE         260   /* the code beside a screen's text */
#define ICON_SIZE       24
#define BUTTON_BOX      30
#define CAP_HEIGHT      0.73f   /* of the em, in the console's font */
/* The marks' colours on the gamepad: cross, circle, triangle, square. */
static const color_t mark_colours[] = { 0x7CB2E8u, 0xFF6666u, 0x40E2A0u, 0xFF69F8u };
#define BUTTON_SIZE     28
#define STATUS_DOT      12
#define NOTES_MAX       960

typedef struct
{
	int button;
	const char *label;
	int primary;                 /* the one × does: its mark in the brand color */
} hint_t;

/* A string in the console's language, English where the translation has none. */
static const char *say(const screen_state_t *s, int id)
{
	const char *text = installer_strings[id][s->lang];
	return text ? text : installer_strings[id][GOWITHME_LANG_EN];
}

/* Which form of a word a number takes: ONE has one and other, FR counts 0 and 1
  * as one, RU and PL have one, few and many, NONE has one form for all. A plural
  * is three strings in a row (S_HOURS_0 to _2); a language with fewer forms
  * repeats its last. */
enum { PLURAL_ONE, PLURAL_FR, PLURAL_RU, PLURAL_PL, PLURAL_NONE };

static const unsigned char plural_rules[GOWITHME_LANG_COUNT] = {
	[GOWITHME_LANG_RU] = PLURAL_RU,
	[GOWITHME_LANG_JA] = PLURAL_NONE,
	[GOWITHME_LANG_FR] = PLURAL_FR,
	[GOWITHME_LANG_KO] = PLURAL_NONE,
	[GOWITHME_LANG_ZH_HANT] = PLURAL_NONE,
	[GOWITHME_LANG_ZH_HANS] = PLURAL_NONE,
	[GOWITHME_LANG_PL] = PLURAL_PL,
	[GOWITHME_LANG_PT_BR] = PLURAL_FR,
	[GOWITHME_LANG_TR] = PLURAL_NONE,
};

static int plural_form(const screen_state_t *s, int n)
{
	const int tens = n % 100, units = n % 10;

	switch(plural_rules[s->lang])
	{
		case PLURAL_ONE: return n == 1 ? 0 : 1;
		case PLURAL_FR: return n < 2 ? 0 : 1;
		case PLURAL_RU:   /* 1 игра, 2 игры, 5 игр, 21 игра, 11 игр */
			if(tens >= 11 && tens <= 14) return 2;
			return units == 1 ? 0 : units >= 2 && units <= 4 ? 1 : 2;
		case PLURAL_PL:   /* 1 gra, 2 gry, 5 gier, 21 gier, 22 gry */
			if(n == 1) return 0;
			return units >= 2 && units <= 4 && !(tens >= 12 && tens <= 14) ? 1 : 2;
	}
	return 0;
}

static const char *say_count(const screen_state_t *s, int first, int n)
{
	return say(s, first + plural_form(s, n));
}

/* The confirm and cancel buttons: on Japanese consoles they are swapped. */
static int confirm_button(const screen_state_t *s) { return s->circle_enter ? BUTTON_CIRCLE : BUTTON_CROSS; }
static int back_button(const screen_state_t *s) { return s->circle_enter ? BUTTON_CROSS : BUTTON_CIRCLE; }

/* ---------- text blocks ---------- */

/* The baseline of a line box line_height × size tall whose top is at top. */
static float baseline_at(const font_t *font, float top, float size, float line_height)
{
	return top + line_baseline(font, size, size * line_height);
}

/* A paragraph whose first line box starts at top, wrapped to max_width; returns
  * where its last line box ends. */
static float draw_block(canvas_t *c, const font_t *font, const char *text, float x, float top, float max_width,
                        float size, float line_height, color_t color)
{
	const float box = size * line_height;
	const float last = draw_paragraph(c, font, text, x, baseline_at(font, top, size, line_height), max_width,
	                                  size, box, color);
	return last - line_baseline(font, size, box) + box;
}

/* The same with one stretch of it, mark, in another color. */
static float draw_marked_block(canvas_t *c, const font_t *font, const char *text, float x, float top,
                               float max_width, float size, float line_height, color_t color, const char *mark,
                               color_t mark_color)
{
	const float box = size * line_height;
	const char *at = mark && mark[0] ? strstr(text, mark) : NULL;
	const float last = draw_paragraph_marked(c, font, text, x, baseline_at(font, top, size, line_height),
	                                         max_width, size, box, color, at, at ? (int)strlen(mark) : 0,
	                                         mark_color);
	return last - line_baseline(font, size, box) + box;
}

/* The screen's title from the top of the body; returns where it ends. */
static float draw_title(canvas_t *c, const assets_t *a, const char *title, float max_width)
{
	return draw_block(c, &a->bold, title, LEFT, BODY_TOP, max_width, TITLE_SIZE, TITLE_LINE, TEXT);
}

/* The lead under a title, 16 units below it. */
static float draw_lead(canvas_t *c, const assets_t *a, const char *text, float top, float max_width,
                       color_t color)
{
	if(max_width > LEAD_MAX) max_width = LEAD_MAX;
	return draw_block(c, &a->regular, text, LEFT, top + 16, max_width, BODY_SIZE, BODY_LINE, color);
}

/* An arrow pointing right, in place of "→": the firmware's Latin fonts lack it. */
static float draw_arrow(canvas_t *c, float x, float baseline, float size, color_t color)
{
	const float width = size * 0.8f, y = baseline - size * 0.29f, arm = size * 0.22f, stroke = size * 0.08f;
	float shaft[] = { x, y, x + width, y };
	float head[] = { x + width - arm, y - arm, x + width, y, x + width - arm, y + arm };
	stroke_path(c, shaft, 2, stroke, color);
	stroke_path(c, head, 3, stroke, color);
	return width;
}

/* An image drawn height units tall, whatever its own pixel density. */
static void draw_image_height(canvas_t *c, const image_t *image, float x, float y, float height)
{
	if(image->rgba == NULL || image->height == 0) return;
	image_t sized = *image;
	sized.density = image->height / height;
	draw_image(c, &sized, x, y);
}

/* ---------- frame ---------- */

/* The wordmark on the left, the version on the right; while an update waits and
  * the person put it off, the version offers it in the brand color. */
static void draw_header(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	if(a->wordmark.rgba)
		draw_image_height(c, &a->wordmark, LEFT, HEADER_TOP + (HEADER_HEIGHT - WORDMARK_HEIGHT) / 2.0f,
		                  WORDMARK_HEIGHT);

	const float top = HEADER_TOP + (HEADER_HEIGHT - CAPTION_SIZE * CAPTION_LINE) / 2;
	const float baseline = baseline_at(&a->regular, top, CAPTION_SIZE, CAPTION_LINE);
	float x = RIGHT;

	if(s->update_version[0] && s->update_postponed)
	{
		char offer[SCREEN_SHORT_TEXT_MAX];
		snprintf(offer, sizeof(offer), say(s, S_UPDATE_TO), s->update_version);
		x -= text_advance(&a->regular, offer, CAPTION_SIZE);
		draw_text(c, &a->regular, offer, x, baseline, CAPTION_SIZE, BRAND);
		x -= text_advance(&a->regular, " · ", CAPTION_SIZE);
		draw_text(c, &a->regular, " · ", x, baseline, CAPTION_SIZE, MUTED);
	}
	x -= text_advance(&a->regular, s->version, CAPTION_SIZE);
	draw_text(c, &a->regular, s->version, x, baseline, CAPTION_SIZE, MUTED);
}

/* Which intro page this is, as dots at the left of the footer. */
static void draw_page_dots(canvas_t *c, const screen_state_t *s)
{
	for(int page = 0; page < WELCOME_PAGES; page++)
		fill_circle(c, LEFT + 5 + page * 18, FOOTER_MIDDLE, 5, page == s->welcome_page ? BRAND : RAISED);
}

/* The rule and the actions at the right, the primary one last. */
static void draw_footer(canvas_t *c, const assets_t *a, const hint_t *hints, int count)
{
	blend_rect(c, LEFT, FOOTER_RULE, RIGHT - LEFT, 2, LINE, LINE_ALPHA);

	const float baseline = baseline_at(&a->regular, FOOTER_MIDDLE - BODY_SIZE * BODY_LINE / 2, BODY_SIZE, BODY_LINE);
	float x = RIGHT;
	for(int i = count - 1; i >= 0; i--)
	{
		x -= text_advance(&a->regular, hints[i].label, BODY_SIZE);
		draw_text(c, &a->regular, hints[i].label, x, baseline, BODY_SIZE, TEXT);
		if(hints[i].button == BUTTON_R1)
		{
			/* A shoulder button: its name on a rounded cap, as tall as a mark. */
			const float cap = BUTTON_SIZE, radius = cap / 2;
			const float name = text_advance(&a->bold, "R1", CAPTION_SIZE);
			const float width = name + 16 > cap ? name + 16 : cap;
			const float top = baseline - CAP_HEIGHT * BODY_SIZE / 2 - cap / 2;
			x -= 8 + width;
			fill_rect(c, x + radius, top, width - 2 * radius, cap, RAISED);
			fill_circle(c, x + radius, top + radius, radius, RAISED);
			fill_circle(c, x + width - radius, top + radius, radius, RAISED);
			draw_text(c, &a->bold, "R1", x + (width - name) / 2, top + radius + CAP_HEIGHT * CAPTION_SIZE / 2, CAPTION_SIZE, TEXT);
			x -= 32;
			continue;
		}
		x -= 8 + BUTTON_BOX;
		/* A mark is as tall as a capital and sits on the same middle, in the
		  * colour it has on the gamepad. */
		draw_button(c, hints[i].button, x + (BUTTON_BOX - BUTTON_SIZE) / 2.0f,
		            baseline - CAP_HEIGHT * BODY_SIZE / 2 - BUTTON_SIZE / 2.0f, BUTTON_SIZE, mark_colours[hints[i].button]);
		x -= 32;
	}
}

/* A dot and a line under the title: how the console is doing. */
static float draw_status(canvas_t *c, const assets_t *a, const char *text, float top, float max_width,
                         color_t dot)
{
	const float box = BODY_SIZE * BODY_LINE;
	fill_circle(c, LEFT + STATUS_DOT / 2.0f, top + box / 2, STATUS_DOT / 2.0f, dot);
	return draw_block(c, &a->regular, text, LEFT + STATUS_DOT + 8, top, max_width - STATUS_DOT - 8,
	                  BODY_SIZE, BODY_LINE, MUTED);
}

/* A note set apart from the screen, as a callout in a document: a box with a
  * brand bar on its left, under the line above it. Each line of the text ('\n')
  * starts a line of its own. The text is laid out once in the background colour
  * to learn its height, then drawn over the box. */
static float draw_note_text(canvas_t *c, const assets_t *a, const char *text, float x, float top, float width,
                            color_t color)
{
	char line[512];
	float y = top;
	for(const char *p = text; *p;)
	{
		const char *end = strchr(p, '\n');
		size_t n = end ? (size_t)(end - p) : strlen(p);
		if(n >= sizeof(line)) n = sizeof(line) - 1;
		memcpy(line, p, n);
		line[n] = 0;
		y = draw_block(c, &a->regular, line, x, y + (p == text ? 0 : 12), width, BODY_SIZE, BODY_LINE, color);
		p = end ? end + 1 : p + strlen(p);
	}
	return y;
}

static float draw_note(canvas_t *c, const assets_t *a, const char *text, float top, float max_width)
{
	const float pad = 24, bar = 6;
	if(max_width > LEAD_MAX + 2 * pad) max_width = LEAD_MAX + 2 * pad;
	const float inset = pad + bar;
	const float box_top = top + 24, text_width = max_width - inset - pad;
	const float bottom = draw_note_text(c, a, text, LEFT + inset, box_top + pad, text_width, BACKGROUND);
	const float height = bottom - box_top + pad;

	fill_round_rect(c, LEFT, box_top, max_width, height, 16, SURFACE);
	fill_round_rect(c, LEFT, box_top, bar, height, bar / 2, BRAND);
	draw_note_text(c, a, text, LEFT + inset, box_top + pad, text_width, TEXT);
	return box_top + height;
}

/* A QR code with a caption under it, centred on centre. */
static void draw_qr_caption(canvas_t *c, const assets_t *a, const char *url, float centre, float top,
                            const char *name, color_t name_color, const char *detail)
{
	draw_qr(c, url, centre - QR_SIDE / 2.0f, top, QR_SIDE);
	float y = top + QR_SIDE + 8;
	const float name_box = BODY_SIZE * CAPTION_LINE;  /* the caption's line height, at Body size */
	draw_text(c, &a->regular, name, centre - text_advance(&a->regular, name, BODY_SIZE) / 2,
	          baseline_at(&a->regular, y, BODY_SIZE, CAPTION_LINE), BODY_SIZE, name_color);
	y += name_box;
	draw_text(c, &a->regular, detail, centre - text_advance(&a->regular, detail, CAPTION_SIZE) / 2,
	          baseline_at(&a->regular, y, CAPTION_SIZE, CAPTION_LINE), CAPTION_SIZE, MUTED);
}

/* ---------- screens ---------- */

/* What someone sees who found the program without knowing the site: what
  * they have opened and what it does, then three steps from here. */
static void draw_welcome(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	const float width = RIGHT - LEFT;

	if(s->welcome_page == 0)
	{
		const int points[] = { S_POINT_BACKGROUND, S_POINT_LINK, S_POINT_FREE };
		float y = draw_title(c, a, say(s, S_WELCOME_TITLE), width);
		y = draw_block(c, &a->regular, say(s, S_WELCOME_LEAD), LEFT, y + 16, 900, BODY_SIZE, BODY_LINE, MUTED) + 32;
		for(int i = 0; i < 3; i++)
		{
			fill_circle(c, LEFT + 5, y + BODY_SIZE * BODY_LINE / 2, 5, BRAND);
			y = draw_block(c, &a->regular, say(s, points[i]), LEFT + 24, y, width - 24, BODY_SIZE, BODY_LINE, TEXT) + 16;
		}
		draw_page_dots(c, s);
		hint_t hints[] = { { back_button(s), say(s, S_EXIT), 0 },
		                   { confirm_button(s), say(s, S_NEXT), 1 } };
		draw_footer(c, a, hints, 2);
		return;
	}

	struct { const char *title, *text; } steps[] = {
		{ say(s, S_LINK_TITLE), say(s, S_SCAN_STEP_TEXT) },
		{ say(s, S_SIGN_IN_TITLE), say(s, S_SIGN_IN_TEXT) },
		{ say(s, S_PLAY_TITLE), say(s, S_PLAY_TEXT) },
	};

	float y = draw_title(c, a, say(s, S_THREE_STEPS), width) + 32;
	for(int i = 0; i < 3; i++)
	{
		/* A brand circle with the digit, the step's name and what it means beside it. */
		const char digit[2] = { (char)('1' + i), 0 };
		const float cx = LEFT + 16, cy = y + 2 + 16;
		fill_circle(c, cx, cy, 16, BRAND);
		draw_text(c, &a->bold, digit, cx - text_advance(&a->bold, digit, CAPTION_SIZE) / 2,
		          cy + ink_middle(&a->bold, (uint32_t)digit[0], CAPTION_SIZE), CAPTION_SIZE, BACKGROUND);

		y = draw_block(c, &a->bold, steps[i].title, LEFT + 48, y, width - 48, BODY_SIZE, BODY_LINE, TEXT);
		y = draw_block(c, &a->regular, steps[i].text, LEFT + 48, y, width - 48, CAPTION_SIZE, CAPTION_LINE, MUTED);
		y += 24;
	}
	draw_page_dots(c, s);
	hint_t hints[] = { { back_button(s), say(s, S_BACK), 0 },
	                   { confirm_button(s), say(s, S_LINK_PS3), 1 } };
	draw_footer(c, a, hints, 2);
}

/* The code as digits with 2 units between them, as the mock-up's letter-spacing. */
static void draw_code(canvas_t *c, const assets_t *a, const char *code, float x, float baseline)
{
	for(const char *p = code; *p; p++)
	{
		const char glyph[2] = { *p, 0 };
		draw_text(c, &a->bold, glyph, x, baseline, CODE_SIZE, TEXT);
		x += text_advance(&a->bold, glyph, CODE_SIZE) + 2;
	}
}

static void draw_pairing(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	const float qr_x = RIGHT - QR_SIDE, width = qr_x - COLUMN_GAP - LEFT;
	char text[SCREEN_TEXT_MAX];

	/* The same screen links a console and, on a linked one, the profile of
	  * whoever else is signed in to it: that one is addressed by name. */
	const int claim = s->screen == SCREEN_CLAIM;
	if(claim) snprintf(text, sizeof(text), say(s, S_CLAIM_NAME), s->claim_name);
	float y = draw_title(c, a, claim ? text : say(s, S_LINK_TITLE), width);
	snprintf(text, sizeof(text), say(s, S_SCAN), s->pair_address);
	y = draw_marked_block(c, &a->regular, text, LEFT, y + 16, width < LEAD_MAX ? width : LEAD_MAX, BODY_SIZE,
	                      BODY_LINE, MUTED, s->pair_address, TEXT);

	char spaced[8];
	if(strlen(s->code) == 6) snprintf(spaced, sizeof(spaced), "%.3s %.3s", s->code, s->code + 3);
	else snprintf(spaced, sizeof(spaced), "%s", s->code);
	y += 32;
	draw_code(c, a, spaced, LEFT, baseline_at(&a->bold, y, CODE_SIZE, CODE_LINE));
	y += CODE_SIZE * CODE_LINE;

	/* A profile's code is renewed by the server, which does not say when. */
	text[0] = 0;
	if(s->retrying)
		snprintf(text, sizeof(text), "%s", say(s, S_RETRYING));
	else if(!claim)
	{
		int left = s->seconds_left < 0 ? 0 : s->seconds_left;
		snprintf(text, sizeof(text), say(s, S_CODE_CHANGES), left / 60, left % 60);
	}
	if(text[0])
		y = draw_block(c, &a->regular, text, LEFT, y + 8, width, CAPTION_SIZE, CAPTION_LINE, s->retrying ? DANGER : MUTED);

	/* The code's middle on the text's middle. */
	draw_qr(c, s->pair_url, qr_x, BODY_TOP + (y - BODY_TOP - QR_SIDE) / 2, QR_SIDE);
	hint_t hints[] = { { BUTTON_TRIANGLE, say(s, S_HELP), 0 },
	                   { back_button(s), say(s, S_EXIT), 0 } };
	draw_footer(c, a, hints, 2);
}

/* The nickname at the end of the owner's page address (".../player/Fire"). */
static const char *profile_nick(const char *url)
{
	const char *slash = strrchr(url, '/');
	return slash ? slash + 1 : "";
}


/* The linked console: whose it is, what it has recorded, and the owner's page as
  * a QR code. When the plugin is not running, the same screen says so and how it
  * comes back, with nothing on the right (owner decision, 2026-12-15). */
static void draw_linked(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	const char *nick = profile_nick(s->profile_url);
	const int running = s->plugin_running;
	float side = 0;

	if(running && nick[0])
	{
		side = QR_SIDE;
		side = fmaxf(side, text_advance(&a->regular, say(s, S_YOUR_PROFILE), BODY_SIZE));
		const char *address = strstr(s->profile_url, "://");
		side = fmaxf(side, text_advance(&a->regular, address ? address + 3 : s->profile_url, CAPTION_SIZE));
	}
	const float width = side > 0 ? RIGHT - side - COLUMN_GAP - LEFT : RIGHT - LEFT;

	float y = draw_title(c, a, nick[0] ? nick : say(s, S_LINKED_TITLE), width);

	if(!running)
	{
		char text[SCREEN_TEXT_MAX];
		y = draw_status(c, a, say(s, S_NOT_RUNNING), y + 8, width, DANGER);
		snprintf(text, sizeof(text), "%s %s", say(s, s->hen ? S_STARTS_HEN : S_STARTS), say(s, S_NOT_COUNTED));
		draw_lead(c, a, text, y, width, MUTED);

		hint_t hints[] = { { BUTTON_TRIANGLE, say(s, S_HELP), 0 },
		                   { BUTTON_R1, say(s, S_SETTINGS), 0 },
		                   { confirm_button(s), say(s, S_DONE), 1 } };
		draw_footer(c, a, hints, 3);
		return;
	}

	/* Without a nickname the title already says the console is linked: the lead
	  * says what happens next instead. */
	if(nick[0]) y = draw_status(c, a, say(s, S_RUNS_BACKGROUND), y + 8, width, BRAND);
	else y = draw_lead(c, a, say(s, S_RUNS_YOUR_PROFILE), y, width, MUTED);
	/* Right after the code is entered, and only then: the PS3 keeps no sessions
	  * of its own, so the history starts here, and the trophies are what comes
	  * from before. It takes the place of the numbers, which are nothing yet. */
	if(s->just_linked) y = draw_note(c, a, say(s, S_HISTORY_STARTS), y, width);
	else if(s->stats_known)
	{
		/* Three tiles: what this profile recorded on this console. */
		const struct { int value, word; } stats[] = {
			{ s->hours, S_HOURS_0 }, { s->games, S_GAMES_0 }, { s->trophies, S_TROPHIES_0 },
		};
		const float top = y + 24, number_box = TITLE_SIZE * TITLE_LINE, label_box = CAPTION_SIZE * CAPTION_LINE;
		const float tile_height = 16 + number_box + label_box + 16;
		float x = LEFT;
		for(int i = 0; i < 3; i++)
		{
			char number[16];
			const char *label = say_count(s, stats[i].word, stats[i].value);
			snprintf(number, sizeof(number), "%d", stats[i].value);
			const float tile = fmaxf(TILE_MIN, 24 + fmaxf(text_advance(&a->bold, number, TITLE_SIZE),
			                                              text_advance(&a->regular, label, CAPTION_SIZE)) + 24);
			fill_round_rect(c, x, top, tile, tile_height, 16, SURFACE);
			draw_text(c, &a->bold, number, x + 24, baseline_at(&a->bold, top + 16, TITLE_SIZE, TITLE_LINE), TITLE_SIZE, TEXT);
			draw_text(c, &a->regular, label, x + 24,
			          baseline_at(&a->regular, top + 16 + number_box, CAPTION_SIZE, CAPTION_LINE), CAPTION_SIZE, MUTED);
			x += tile + 16;
		}
		y = draw_block(c, &a->regular, say(s, S_RECORDED_HERE), LEFT, top + tile_height + 8, width,
		               CAPTION_SIZE, CAPTION_LINE, MUTED);
	}

	/* Under the code, the address it opens, for whoever would rather type it. */
	if(nick[0])
	{
		const char *address = strstr(s->profile_url, "://");
		const float block = QR_SIDE + 8 + BODY_SIZE * CAPTION_LINE + CAPTION_SIZE * CAPTION_LINE;
		draw_qr_caption(c, a, s->profile_url, RIGHT - side / 2, BODY_TOP + (y - BODY_TOP - block) / 2,
		                say(s, S_YOUR_PROFILE), BRAND,
		                address ? address + 3 : s->profile_url);
	}

	hint_t hints[4];
	int count = 0;
	hints[count++] = (hint_t){ BUTTON_TRIANGLE, say(s, S_HELP), 0 };
	hints[count++] = (hint_t){ BUTTON_R1, say(s, S_SETTINGS), 0 };
	if(s->update_version[0]) hints[count++] = (hint_t){ BUTTON_SQUARE, say(s, S_UPDATE), 0 };
	hints[count++] = (hint_t){ confirm_button(s), say(s, S_DONE), 1 };
	draw_footer(c, a, hints, count);
}

/* What a linked console lets its owner change, as a list of the kind the
  * console's own settings use: rows between thin rules, the name on the left and
  * the value on the right, the row under the cursor raised inside a brand frame.
  * First whether the plugin shows notifications in the XMB, with a line under it
  * saying what they are; then, apart, linking again and removing the tracker. */
#define SETTINGS_WIDTH 720
#define SETTINGS_ROW   68
static void draw_settings(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	float top = draw_title(c, a, say(s, S_SETTINGS), RIGHT - LEFT) + 24;
	const float pad = 16, width = SETTINGS_WIDTH;
	const char *labels[] = { say(s, S_XMB_NOTIFICATIONS), say(s, S_LINK_AGAIN), say(s, S_REMOVE_PLUGIN) };
	for(int i = 0; i < 3; i++)
	{
		if(i == 0 || i == 1) blend_rect(c, LEFT, top, width, 1, LINE, LINE_ALPHA);
		if(i == s->settings_row)
		{
			fill_round_rect(c, LEFT - 6, top - 2, width + 12, SETTINGS_ROW + 5, 8, BRAND);
			fill_round_rect(c, LEFT - 3, top + 1, width + 6, SETTINGS_ROW - 1, 5, RAISED);
		}
		const float baseline = baseline_at(&a->regular, top + (SETTINGS_ROW - BODY_SIZE * BODY_LINE) / 2, BODY_SIZE, BODY_LINE);
		if(i == 0)
		{
			const char *value = say(s, s->popups ? S_SETTING_ON : S_SETTING_OFF);
			draw_text(c, &a->regular, value, LEFT + width - pad - text_advance(&a->regular, value, BODY_SIZE), baseline,
			          BODY_SIZE, s->popups ? BRAND : MUTED);
		}
		draw_text(c, &a->regular, labels[i], LEFT + pad, baseline, BODY_SIZE, i == 2 ? DANGER : TEXT);
		top += SETTINGS_ROW;
		if(i != s->settings_row && i + 1 != s->settings_row) blend_rect(c, LEFT, top, width, 1, LINE, LINE_ALPHA);
		if(i == 0)
		{
			if(s->settings_row == 1) blend_rect(c, LEFT, top, width, 1, LINE, LINE_ALPHA);
			top = draw_block(c, &a->regular, say(s, S_XMB_NOTIFICATIONS_TEXT), LEFT + pad, top + 10,
			                 width - 2 * pad, CAPTION_SIZE, CAPTION_LINE, MUTED) + 48;
		}
	}
	hint_t hints[] = { { back_button(s), say(s, S_BACK), 0 },
	                   { confirm_button(s), say(s, S_SELECT), 1 } };
	draw_footer(c, a, hints, 2);
}

/* A newer version: from which to which, and what changed, in English. */
static void draw_update(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	float y = draw_title(c, a, say(s, S_UPDATE_TITLE), RIGHT - LEFT) + 8;

	const float baseline = baseline_at(&a->regular, y, BODY_SIZE, BODY_LINE);
	const float space = text_advance(&a->regular, " ", BODY_SIZE);
	float x = LEFT + draw_text(c, &a->regular, s->version, LEFT, baseline, BODY_SIZE, MUTED) + space;
	x += draw_arrow(c, x, baseline, BODY_SIZE, MUTED) + space;
	draw_text(c, &a->regular, s->update_version, x, baseline, BODY_SIZE, BRAND);
	y += BODY_SIZE * BODY_LINE + 32;

	/* The notes beside a bar, 16 units apart, as many whole ones as the body holds
	  * (draw_block measures without a canvas). */
	const float top = y;
	for(int i = 0; i < s->update_note_count && i < UPDATE_NOTES_MAX; i++)
	{
		const float from = i > 0 ? y + 16 : y;
		const float note_x = LEFT + 4 + 24;
		if(draw_block(NULL, &a->regular, s->update_notes[i], note_x, from, NOTES_MAX, BODY_SIZE, BODY_LINE, TEXT) > BODY_BOTTOM)
			break;
		y = draw_block(c, &a->regular, s->update_notes[i], note_x, from, NOTES_MAX, BODY_SIZE, BODY_LINE, TEXT);
	}
	if(y > top) fill_rect(c, LEFT, top, 4, y - top, RAISED);

	hint_t hints[] = { { back_button(s), say(s, S_LATER), 0 },
	                   { confirm_button(s), say(s, S_UPDATE), 1 } };
	draw_footer(c, a, hints, 2);
}

const char *wide_font_file(int lang, int bold)
{
	switch(lang)
	{
		case GOWITHME_LANG_JA: return bold ? "SCE-PS3-NR-B-JPN.TTF" : "SCE-PS3-NR-R-JPN.TTF";
		case GOWITHME_LANG_KO: return bold ? "SCE-PS3-YG-B-KOR.TTF" : "SCE-PS3-YG-R-KOR.TTF";
		case GOWITHME_LANG_ZH_HANT:
		case GOWITHME_LANG_ZH_HANS: return "SCE-PS3-DH-R-CGB.TTF";
	}
	return NULL;
}

int help_manages(const screen_state_t *s)
{
	return s->help_from == SCREEN_LINKED;
}

/* Where to write, as QR codes a phone can open: the site's support contacts
  * (src/public/brand.js in the server repository) and this repository. From the
  * linked-console screen, help also sends a report; linking again and removing
  * the plugin are in Settings: what is needed rarely does not stand on the screen seen
  * every time. */
static void draw_help(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	struct { const char *url; const image_t *icon; const char *name, *detail; } contacts[] = {
		{ "https://t.me/gowithme_club_support", &a->telegram, "Telegram", "@gowithme_club_support" },
		{ "https://discord.gg/Zyn8TFWPEv", &a->discord, "Discord", say(s, S_SUPPORT_CHANNEL) },
		{ "https://github.com/gowithme-club/ps3-playtime-tracker", &a->github, "GitHub", "gowithme-club/\nps3-playtime-tracker" },
	};

	float y = draw_title(c, a, say(s, S_HELP), RIGHT - LEFT);
	/* The lead takes the whole width here: on two lines it pushes the codes onto
	  * the footer's rule. */
	y = draw_block(c, &a->regular, say(s, S_HELP_LEAD), LEFT, y + 16, RIGHT - LEFT, BODY_SIZE, BODY_LINE, MUTED) + 32;

	/* Three equal columns across the whole width, 48 units apart; everything in
	  * a column starts at its left edge. */
	const float column = (RIGHT - LEFT - 2 * COLUMN_GAP) / 3;

	float x = LEFT;
	for(int i = 0; i < 3; i++)
	{
		const int has_icon = contacts[i].icon->rgba != NULL;
		draw_qr(c, contacts[i].url, x, y, QR_SIZE);

		const float row_top = y + QR_SIZE + 8, row_box = BODY_SIZE * BODY_LINE;
		float pen = x;
		if(has_icon)
		{
			draw_image_height(c, contacts[i].icon, pen, row_top + (row_box - ICON_SIZE) / 2, ICON_SIZE);
			pen += ICON_SIZE + 8;
		}
		draw_text(c, &a->regular, contacts[i].name, pen, baseline_at(&a->regular, row_top, BODY_SIZE, BODY_LINE),
		          BODY_SIZE, TEXT);
		/* A caption may break at a "\n": the repository's name is wider than its column. */
		const char *line = contacts[i].detail;
		for(float top = row_top + row_box; line; top += CAPTION_SIZE * CAPTION_LINE)
		{
			char part[64];
			const char *end = strchr(line, '\n');
			snprintf(part, sizeof(part), "%.*s", end ? (int)(end - line) : (int)strlen(line), line);
			draw_text(c, &a->regular, part, x, baseline_at(&a->regular, top, CAPTION_SIZE, CAPTION_LINE), CAPTION_SIZE,
			          MUTED);
			line = end ? end + 1 : NULL;
		}
		x += column + COLUMN_GAP;
	}

	if(help_manages(s))
	{
		hint_t hints[] = { { BUTTON_R1, say(s, S_SEND_REPORT), 0 },
		                   { back_button(s), say(s, S_BACK), 1 } };
		draw_footer(c, a, hints, 2);
		return;
	}
	hint_t hints[] = { { back_button(s), say(s, S_BACK), 1 } };
	draw_footer(c, a, hints, 1);
}

static float draw_message(canvas_t *c, const assets_t *a, const char *title, const char *lead)
{
	float y = draw_title(c, a, title, RIGHT - LEFT);
	if(lead && lead[0]) y = draw_lead(c, a, lead, y, RIGHT - LEFT, MUTED);
	return y;
}

/* The report from help: its code to send to support, as large as the pairing
  * code, or why it did not go. */
static void draw_report(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	char text[SCREEN_SHORT_TEXT_MAX];
	float y;

	switch(s->report)
	{
		case REPORT_SENDING:
			draw_message(c, a, say(s, S_SENDING_REPORT), NULL);
			return;
		case REPORT_SENT:
			y = draw_message(c, a, say(s, S_REPORT_SENT), say(s, S_REPORT_CODE));
			draw_code(c, a, s->report_code, LEFT, baseline_at(&a->bold, y + 32, CODE_SIZE, CODE_LINE));
			break;
		default:
			y = draw_message(c, a, say(s, S_REPORT_FAILED),
			                 say(s, s->report == REPORT_OFFLINE ? S_OFFLINE_TEXT : S_NO_CODE_TEXT));
			if(s->failure_detail[0])
			{
				snprintf(text, sizeof(text), say(s, S_SUPPORT_CODE), s->failure_detail);
				draw_block(c, &a->regular, text, LEFT, y + 32, RIGHT - LEFT, CAPTION_SIZE, CAPTION_LINE, MUTED);
			}
			break;
	}
	hint_t hints[] = { { back_button(s), say(s, S_BACK), 1 } };
	draw_footer(c, a, hints, 1);
}

static void draw_failed(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	float y;
	switch(s->failure)
	{
		case FAILURE_INSTALL:
			y = draw_message(c, a, say(s, S_INSTALL_FAILED), say(s, S_INSTALL_FAILED_TEXT));
			break;
		case FAILURE_REFUSED:
			y = draw_message(c, a, say(s, S_NO_CODE), say(s, S_NO_CODE_TEXT));
			break;
		case FAILURE_UPDATE:
			y = draw_message(c, a, say(s, S_UPDATE_FAILED), say(s, S_NO_CODE_TEXT));
			break;
		default:
			y = draw_message(c, a, say(s, S_OFFLINE), say(s, S_OFFLINE_TEXT));
			break;
	}
	if(s->failure_detail[0])
	{
		char text[SCREEN_SHORT_TEXT_MAX];
		snprintf(text, sizeof(text), say(s, S_SUPPORT_CODE), s->failure_detail);
		draw_block(c, &a->regular, text, LEFT, y + 32, RIGHT - LEFT, CAPTION_SIZE, CAPTION_LINE, MUTED);
	}
	hint_t hints[] = { { BUTTON_TRIANGLE, say(s, S_HELP), 0 },
	                   { back_button(s), say(s, S_EXIT), 0 },
	                   { confirm_button(s), say(s, S_TRY_AGAIN), 1 } };
	draw_footer(c, a, hints, 3);
}

/* A screen's body is laid out from the top line down; once drawn, the linked screen's is moved to
  * the middle of the space between the header and the footer's rule, so a short
  * screen does not hang under the header. Done on the pixels: the rows between
  * the first and the last that carry anything but background. */
static void centre_body(canvas_t *c)
{
	const int top = c->top + (int)(112 * c->scale), bottom = c->top + (int)((FOOTER_RULE - 8) * c->scale);
	int first = -1, last = -1;

	if(top < 0 || bottom > c->height || bottom <= top) return;
	for(int y = top; y < bottom; y++)
	{
		const uint32_t *row = c->pixels + (size_t)y * c->stride;
		for(int x = 0; x < c->width; x++)
			if((row[x] & 0xFFFFFF) != BACKGROUND) { if(first < 0) first = y; last = y; break; }
	}
	if(first < 0) return;

	const int height = last - first + 1, to = top + (bottom - top - height) / 2;
	if(to == first) return;
	memmove(c->pixels + (size_t)to * c->stride, c->pixels + (size_t)first * c->stride,
	        (size_t)height * c->stride * sizeof(uint32_t));
	for(int y = top; y < bottom; y++)
	{
		if(y >= to && y < to + height) continue;
		uint32_t *row = c->pixels + (size_t)y * c->stride;
		for(int x = 0; x < c->width; x++) row[x] = BACKGROUND;
	}
}

void draw_screen(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	fill_rect(c, -c->left / c->scale - 1, -c->top / c->scale - 1,
	          c->width / c->scale + 2, c->height / c->scale + 2, BACKGROUND);
	draw_header(c, a, s);

	switch(s->screen)
	{
		case SCREEN_WELCOME:
			draw_welcome(c, a, s);
			break;
		case SCREEN_INSTALLING:
			draw_message(c, a, say(s, S_INSTALLING), NULL);
			break;
		case SCREEN_CONNECTING:
			draw_message(c, a, say(s, S_GETTING_CODE), NULL);
			break;
		case SCREEN_PAIRING:
		case SCREEN_CLAIM:
			draw_pairing(c, a, s);
			break;
		case SCREEN_UPDATING:
			draw_message(c, a, say(s, S_UPDATE_DOWNLOADING), NULL);
			break;
		case SCREEN_LINKED:
			draw_linked(c, a, s);
			break;
		case SCREEN_CONFIRM_REMOVE:
		{
			draw_message(c, a, say(s, S_REMOVE_TITLE), say(s, S_REMOVE_TEXT));
			hint_t hints[] = { { back_button(s), say(s, S_CANCEL), 0 },
			                   { confirm_button(s), say(s, S_REMOVE), 1 } };
			draw_footer(c, a, hints, 2);
			break;
		}
		case SCREEN_REMOVED:
		{
			draw_message(c, a, say(s, S_REMOVED_TITLE),
			             s->plugin_running ? say(s, S_REMOVED_RUNNING) : say(s, S_REMOVED_GONE));
			hint_t hints[] = { { confirm_button(s), say(s, S_EXIT), 1 } };
			draw_footer(c, a, hints, 1);
			break;
		}
		case SCREEN_FAILED:
			draw_failed(c, a, s);
			break;
		case SCREEN_HELP:
			draw_help(c, a, s);
			break;
		case SCREEN_UPDATE:
			draw_update(c, a, s);
			break;
		case SCREEN_REPORT:
			draw_report(c, a, s);
			break;
		case SCREEN_SETTINGS:
			draw_settings(c, a, s);
			break;
	}
	if(s->screen == SCREEN_LINKED || s->screen == SCREEN_PAIRING || s->screen == SCREEN_CLAIM) centre_body(c);
}
