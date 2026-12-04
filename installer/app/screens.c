#include "screens.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* The site's dark theme (src/public/tokens.css in the server repository). */
#define BACKGROUND 0x16181Au
#define TEXT       0xF2F3F4u
#define MUTED      0x9A9EA3u
#define BRAND      0xC7F547u
#define DANGER     0xFF7B72u

#define LEFT            96
#define RIGHT           (LAYOUT_WIDTH - 96)
#define TITLE_BASELINE  214
#define LEAD_BASELINE   266
#define LEAD_SIZE       26
#define FOOTER_BASELINE 668
/* All QR codes stand on this line, whatever their size: the codes and
  * the captions under them do not jump from screen to screen. */
#define QR_BOTTOM       516

typedef struct
{
	int button;
	const char *label;
} hint_t;

static const char *say(const screen_state_t *s, const char *ru, const char *en)
{
	return s->ru ? ru : en;
}

/* The confirm and cancel buttons: on Japanese consoles they are swapped. */
static int confirm_button(const screen_state_t *s) { return s->circle_enter ? BUTTON_CIRCLE : BUTTON_CROSS; }
static int back_button(const screen_state_t *s) { return s->circle_enter ? BUTTON_CROSS : BUTTON_CIRCLE; }

static void draw_header(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	draw_image(c, &a->wordmark, LEFT, 72);
	int width = text_width(&a->regular, s->version, 22);
	draw_text(c, &a->regular, s->version, RIGHT - width, 102, 22, MUTED);
}

/* One line in the margins: a title that does not fit in 44 px is set smaller. */
static void draw_title(canvas_t *c, const assets_t *a, const char *title)
{
	float size = 44;
	int width = text_width(&a->bold, title, size);
	if(width > RIGHT - LEFT) size = size * (RIGHT - LEFT) / width;
	draw_text(c, &a->bold, title, LEFT, TITLE_BASELINE, size, TEXT);
}

static int draw_lead(canvas_t *c, const assets_t *a, const char *text, float max_width, color_t color)
{
	return draw_paragraph(c, &a->regular, text, LEFT, LEAD_BASELINE, max_width, LEAD_SIZE, 36, color);
}

/* The buttons and what they do, at the bottom right. */
static void draw_hints(canvas_t *c, const assets_t *a, const hint_t *hints, int count)
{
	float x = RIGHT;
	for(int i = count - 1; i >= 0; i--)
	{
		x -= text_width(&a->regular, hints[i].label, 24);
		draw_text(c, &a->regular, hints[i].label, x, FOOTER_BASELINE, 24, TEXT);
		x -= button_width(26) + 10;
		draw_button(c, hints[i].button, x, FOOTER_BASELINE + 1, 26, TEXT);
		x -= 36;
	}
}

static void draw_footer_rule(canvas_t *c)
{
	blend_rect(c, LEFT, 624, RIGHT - LEFT, 2, TEXT, 36);
}

static void draw_pairing(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	const int qr_size = 344, qr_x = RIGHT - qr_size, qr_y = QR_BOTTOM - qr_size;
	char text[256];

	draw_title(c, a, say(s, "Привяжите консоль", "Link this console"));
	snprintf(text, sizeof(text), say(s, "Отсканируйте QR-код телефоном или введите код на %s",
	                                    "Scan the QR code or enter the code at %s"), s->pair_address);
	draw_lead(c, a, text, qr_x - LEFT - 48, MUTED);

	const int baseline = 450;
	char spaced[8];
	if(strlen(s->code) == 6) snprintf(spaced, sizeof(spaced), "%.3s %.3s", s->code, s->code + 3);
	else snprintf(spaced, sizeof(spaced), "%s", s->code);
	draw_text(c, &a->bold, spaced, LEFT - 4, baseline, 100, TEXT);

	if(s->retrying)
		snprintf(text, sizeof(text), "%s", say(s, "Нет связи с gowithme.club, пробуем снова",
		                                         "Can't reach gowithme.club, retrying"));
	else
	{
		int left = s->seconds_left < 0 ? 0 : s->seconds_left;
		snprintf(text, sizeof(text), say(s, "Код сменится через %d:%02d", "The code changes in %d:%02d"),
		         left / 60, left % 60);
	}
	draw_text(c, &a->regular, text, LEFT, baseline + 48, 24, s->retrying ? DANGER : MUTED);

	draw_qr(c, s->pair_url, qr_x, qr_y, qr_size);
	draw_footer_rule(c);
	hint_t hints[] = { { BUTTON_TRIANGLE, say(s, "Помощь", "Help") },
	                   { back_button(s), say(s, "Выйти", "Exit") } };
	draw_hints(c, a, hints, 2);
}

/* One line no wider than max_width: one that does not fit is set smaller, down to 18 px. */
static float fit_size(const font_t *font, const char *text, float size, float max_width)
{
	int width = text_width(font, text, size);
	if(width > max_width) size = size * max_width / width;
	return size < 18 ? 18 : size;
}

static void draw_centered(canvas_t *c, const font_t *font, const char *text, float centre, float baseline,
                          float size, float max_width, color_t color)
{
	size = fit_size(font, text, size, max_width);
	draw_text(c, font, text, centre - text_width(font, text, size) / 2.0f, baseline, size, color);
}

/* A QR code with a caption saying where it leads, centered on centre. */
static void draw_labelled_qr(canvas_t *c, const assets_t *a, const char *url, float centre, float top, float size,
                             const image_t *icon, const char *name, color_t name_color, const char *detail,
                             float max_width)
{
	draw_qr(c, url, centre - size / 2, top, size);
	const float name_baseline = top + size + 42;
	if(icon != NULL && icon->rgba != NULL)
	{
		const float gap = 10, icon_width = icon->width / icon->density;
		const int name_width = text_width(&a->regular, name, 24);
		const float x = centre - (icon_width + gap + name_width) / 2;
		draw_image(c, icon, x, name_baseline - 22);
		draw_text(c, &a->regular, name, x + icon_width + gap, name_baseline, 24, name_color);
	}
	else draw_centered(c, &a->bold, name, centre, name_baseline, 26, max_width, name_color);
	draw_centered(c, &a->regular, detail, centre, name_baseline + 30, 20, max_width, MUTED);
}

/* The nickname at the end of the owner's page address (".../player/Fire"). */
static const char *profile_nick(const char *url)
{
	const char *slash = strrchr(url, '/');
	return slash ? slash + 1 : "";
}

/* An arrow from the end of a line to what the line names: it leaves the text at
  * the level of lowercase letters and turns a quarter turn down to tip_x, tip_y. */
static void draw_turn_arrow(canvas_t *c, float from_x, float from_y, float tip_x, float tip_y, color_t color)
{
	const float arm = 14, spread = 0.62f;
	const int steps = 24;
	float xy[(24 + 4) * 2];
	int n = 0;
	const float x = tip_x + 0.5f, y = tip_y + 0.5f;
	const float reach = x - (from_x + 0.5f), drop = y - (from_y + 0.5f);

	for(int step = 0; step <= steps; step++, n++)
	{
		const float turn = 1.5707963f * step / steps;
		xy[n * 2] = x - reach + reach * sinf(turn);
		xy[n * 2 + 1] = y - drop * cosf(turn);
	}
	xy[n * 2] = x - arm * sinf(spread); xy[n * 2 + 1] = y - arm * cosf(spread); n++;
	xy[n * 2] = x;                      xy[n * 2 + 1] = y;                      n++;
	xy[n * 2] = x + arm * sinf(spread); xy[n * 2 + 1] = y - arm * cosf(spread); n++;
	stroke_path(c, xy, n, 3, color);
}

/* Whose profile: the owner's page as a QR code and the nickname under it, on the right, under
  * the lead line that ends with "profile"; an arrow from that word to the
  * code. While the page is unknown, the line says "your profile" and there is no code. */
static void draw_linked(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	const char *nick = profile_nick(s->profile_url);
	const int qr_size = 196, qr_top = QR_BOTTOM - qr_size;

	draw_title(c, a, say(s, "Консоль привязана", "Console linked"));

	if(!s->plugin_running)
	{
		draw_lead(c, a, s->hen ? say(s, "Плагин запустится после перезагрузки консоли и включения HEN.",
		                             "The plugin starts after you restart the console and enable HEN.")
		                       : say(s, "Плагин запустится после перезагрузки консоли.",
		                             "The plugin starts after you restart the console."),
		          RIGHT - LEFT, DANGER);
	}
	else if(!nick[0])
	{
		draw_lead(c, a, say(s, "Плагин работает в фоне: игры и часы загружаются в ваш профиль на gowithme.club.",
		                    "The plugin runs in the background: games and hours go to your gowithme.club profile."),
		          RIGHT - LEFT, MUTED);
	}
	else
	{
		const char *lead = say(s, "Плагин работает в фоне: игры и часы загружаются в профиль",
		                       "The plugin runs in the background: games and hours go to the profile");
		const int baseline = draw_lead(c, a, lead, RIGHT - LEFT, MUTED);
		const int width = 260, qr_centre = RIGHT - width / 2;
		/* The arrow comes down to the middle of the code or as close to it as
		  * the line allows; a two-line lead goes without it. */
		const int from = LEFT + text_width(&a->regular, lead, LEAD_SIZE) + 16;
		const int tip = from + 40 > qr_centre ? from + 40 : qr_centre;
		if(baseline == LEAD_BASELINE && tip <= qr_centre + qr_size / 2 - 20)
			draw_turn_arrow(c, from, LEAD_BASELINE - 8, tip, qr_top - 12, BRAND);
	}

	if(nick[0])
		draw_labelled_qr(c, a, s->profile_url, RIGHT - 130, qr_top, qr_size, NULL, nick, BRAND,
		                 say(s, "профиль на gowithme.club", "profile on gowithme.club"), 260);

	draw_footer_rule(c);
	hint_t hints[] = { { BUTTON_TRIANGLE, say(s, "Помощь", "Help") },
	                   { confirm_button(s), say(s, "Готово", "Done") } };
	draw_hints(c, a, hints, 2);
}

int help_manages(const screen_state_t *s)
{
	return s->help_from == SCREEN_LINKED;
}

/* Where to write, as QR codes a phone can open: the site's support contacts
  * (src/public/brand.js in the server repository) and this repository. From the
  * linked-console screen, help is also where one pairs again and
  * removes the plugin: what is needed rarely does not stand on the screen seen
  * every time. */
static void draw_help(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	struct { const char *url; const image_t *icon; const char *name, *detail; } contacts[] = {
		{ "https://t.me/gowithme_club_support", &a->telegram, "Telegram", "@gowithme_club_support" },
		{ "https://discord.gg/Zyn8TFWPEv", &a->discord, "Discord", say(s, "Канал #support", "The #support channel") },
		{ "https://github.com/gowithme-club/ps3-playtime-tracker", &a->github, "GitHub", say(s, "Открытый код", "Open source") },
	};
	const int count = 3, column = (RIGHT - LEFT) / count;

	draw_title(c, a, say(s, "Помощь", "Help"));
	draw_lead(c, a, say(s, "Есть вопрос или что-то не работает? Пишите — с радостью поможем.",
	                    "Got a question, or something isn't working? Write to us, we're happy to help."),
	          RIGHT - LEFT, MUTED);
	for(int i = 0; i < count; i++)
		draw_labelled_qr(c, a, contacts[i].url, LEFT + column * i + column / 2, QR_BOTTOM - 200, 200,
		                 contacts[i].icon, contacts[i].name, TEXT, contacts[i].detail, column - 32);

	draw_footer_rule(c);
	if(help_manages(s))
	{
		hint_t hints[] = { { BUTTON_SQUARE, say(s, "Привязать заново", "Link again") },
		                   { BUTTON_TRIANGLE, say(s, "Удалить плагин", "Remove the plugin") },
		                   { back_button(s), say(s, "Назад", "Back") } };
		draw_hints(c, a, hints, 3);
		return;
	}
	hint_t hints[] = { { back_button(s), say(s, "Назад", "Back") } };
	draw_hints(c, a, hints, 1);
}

static void draw_message(canvas_t *c, const assets_t *a, const char *title, const char *lead)
{
	draw_title(c, a, title);
	if(lead && lead[0]) draw_lead(c, a, lead, RIGHT - LEFT, MUTED);
}

static void draw_failed(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	switch(s->failure)
	{
		case FAILURE_INSTALL:
			draw_message(c, a, say(s, "Не удалось установить плагин", "Couldn't install the plugin"),
			             say(s, "Проверьте, что на диске консоли есть место, и попробуйте ещё раз.",
			                 "Check that the console's hard drive has free space, and try again."));
			break;
		case FAILURE_REFUSED:
			draw_message(c, a, say(s, "Не удалось получить код", "Couldn't get a code"),
			             say(s, "Попробуйте ещё раз через минуту.", "Try again in a minute."));
			break;
		default:
			draw_message(c, a, say(s, "Нет связи с gowithme.club", "Can't reach gowithme.club"),
			             say(s, "Проверьте подключение консоли к интернету. Если обновления заблокированы через DNS, разрешите gowithme.club.",
			                 "Check the console's internet connection. If you block updates through DNS, let gowithme.club through."));
			break;
	}
	if(s->failure_detail[0])
	{
		char text[96];
		snprintf(text, sizeof(text), say(s, "Код для поддержки: %s", "Code for support: %s"), s->failure_detail);
		draw_text(c, &a->regular, text, LEFT, 400, 22, MUTED);
	}
	draw_footer_rule(c);
	hint_t hints[] = { { BUTTON_TRIANGLE, say(s, "Помощь", "Help") },
	                   { confirm_button(s), say(s, "Повторить", "Try again") },
	                   { back_button(s), say(s, "Выйти", "Exit") } };
	draw_hints(c, a, hints, 3);
}

/* Which intro page this is, shown as dots by the buttons. */
static void draw_page_dots(canvas_t *c, const screen_state_t *s)
{
	for(int page = 0; page < WELCOME_PAGES; page++)
		fill_circle(c, LEFT + 6 + page * 22, FOOTER_BASELINE - 8, 5, page == s->welcome_page ? BRAND : MUTED);
}

/* What someone sees who found the program without knowing the site: what
  * gowithme.club is, in the words of the home page, then three steps from here. */
static void draw_welcome(canvas_t *c, const assets_t *a, const screen_state_t *s)
{
	if(s->welcome_page == 0)
	{
		draw_text(c, &a->bold, say(s, "Вся ваша игровая история.", "Your whole gaming history."), LEFT, 246, 60, TEXT);
		draw_text(c, &a->bold, say(s, "В одном профиле.", "In one profile."), LEFT, 318, 60, BRAND);
		draw_text(c, &a->regular, say(s, "Бесплатный кросс-платформенный трекер игровой статистики.",
		                              "Free cross-platform game tracker."), LEFT, 386, 28, MUTED);
		draw_text(c, &a->regular, say(s, "PlayStation, Steam, Xbox, Nintendo и прошитые консоли",
		                              "PlayStation, Steam, Xbox, Nintendo and jailbroken consoles"), LEFT, 470, 24, TEXT);
		draw_footer_rule(c);
		draw_page_dots(c, s);
		hint_t hints[] = { { back_button(s), say(s, "Выйти", "Exit") },
		                   { confirm_button(s), say(s, "Далее", "Next") } };
		draw_hints(c, a, hints, 2);
		return;
	}

	struct { const char *title, *text; } steps[] = {
		{ say(s, "Привяжите консоль", "Link this console"),
		  say(s, "Отсканируйте QR-код телефоном на следующем экране.", "Scan the QR code on the next screen with your phone.") },
		{ say(s, "Войдите на сайт", "Sign in"),
		  say(s, "Через Google, Telegram или Discord.", "With Google, Telegram or Discord.") },
		{ say(s, "Играйте", "Play"),
		  say(s, "Игры и часы появятся в профиле.", "Games and hours show up in your profile.") },
	};

	draw_title(c, a, say(s, "Три шага — дальше всё само.", "Three steps. The rest runs itself."));
	int baseline = 318;
	for(int i = 0; i < 3; i++, baseline += 96)
	{
		char digit[2] = { (char)('1' + i), 0 };
		fill_circle(c, LEFT + 22, baseline - 10, 22, BRAND);
		draw_text(c, &a->bold, digit, LEFT + 22 - text_width(&a->bold, digit, 26) / 2.0f, baseline, 26, BACKGROUND);
		draw_text(c, &a->bold, steps[i].title, LEFT + 68, baseline - 4, 26, TEXT);
		draw_text(c, &a->regular, steps[i].text, LEFT + 68, baseline + 34, 22, MUTED);
	}
	draw_footer_rule(c);
	draw_page_dots(c, s);
	hint_t hints[] = { { back_button(s), say(s, "Назад", "Back") },
	                   { confirm_button(s), say(s, "Привязать PS3", "Link this PS3") } };
	draw_hints(c, a, hints, 2);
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
			draw_message(c, a, say(s, "Устанавливаем плагин…", "Installing the plugin…"), NULL);
			break;
		case SCREEN_CONNECTING:
			draw_message(c, a, say(s, "Получаем код…", "Getting a code…"), NULL);
			break;
		case SCREEN_PAIRING:
			draw_pairing(c, a, s);
			break;
		case SCREEN_LINKED:
			draw_linked(c, a, s);
			break;
		case SCREEN_CONFIRM_REMOVE:
		{
			draw_message(c, a, say(s, "Удалить плагин?", "Remove the plugin?"),
			             say(s, "Консоль перестанет отправлять игры на gowithme.club. История в профиле останется.",
			                 "The console will stop sending games to gowithme.club. The history on your profile stays."));
			draw_footer_rule(c);
			hint_t hints[] = { { back_button(s), say(s, "Отмена", "Cancel") },
			                   { confirm_button(s), say(s, "Удалить", "Remove") } };
			draw_hints(c, a, hints, 2);
			break;
		}
		case SCREEN_REMOVED:
		{
			draw_message(c, a, say(s, "Плагин удалён", "Plugin removed"),
			             s->plugin_running
			                 ? say(s, "Он перестанет работать после перезагрузки консоли.",
			                       "It stops once you restart the console.")
			                 : say(s, "Чтобы вернуть его, откройте это приложение снова.",
			                       "Open this app again to bring it back."));
			draw_footer_rule(c);
			hint_t hints[] = { { confirm_button(s), say(s, "Выйти", "Exit") } };
			draw_hints(c, a, hints, 1);
			break;
		}
		case SCREEN_FAILED:
			draw_failed(c, a, s);
			break;
		case SCREEN_HELP:
			draw_help(c, a, s);
			break;
	}
}
