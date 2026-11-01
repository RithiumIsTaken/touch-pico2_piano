#include "menu.h"

#include <stdio.h>
#include <string.h>

#include "oled.h"
#include "menu_config.h"

//--------------------------------------------------------------------+
// Configuration and tree access
//--------------------------------------------------------------------+

// an item whose colour is "whatever the current sound is", used for the
// AUTO entry under LIGHTS > COLOR
#define COL_SOUND	((uint8_t)COL_COUNT)

#define K_SUB		MENU_ITEM_SUB
#define K_PICK		MENU_ITEM_PICK
#define K_VALUE		MENU_ITEM_VALUE
#define K_TOGGLE	MENU_ITEM_TOGGLE
#define K_INFO		MENU_ITEM_INFO
#define T_NONE		MENU_TARGET_NONE
#define T_SOUND		MENU_TARGET_SOUND
#define T_COLOR		MENU_TARGET_COLOR
#define T_VOLUME	MENU_TARGET_VOLUME
#define T_BRIGHT	MENU_TARGET_BRIGHTNESS
#define T_GLOW		MENU_TARGET_GLOW

typedef MenuConfigItem Item;

static const MenuConfigItem* sound_item(uint8_t index)
{
	const MenuConfigPage* page = &menu_config_pages[MENU_PAGE_SOUND];
	for (uint8_t i = 0; i < page->item_count; ++i) {
		const MenuConfigItem* item = &menu_config_items[page->first_item + i];
		if (item->kind != K_PICK || item->target != T_SOUND) continue;
		if (index-- == 0) return item;
	}
	return NULL;
}

static uint8_t sound_count(void)
{
	const MenuConfigPage* page = &menu_config_pages[MENU_PAGE_SOUND];
	uint8_t count = 0;
	for (uint8_t i = 0; i < page->item_count; ++i) {
		const MenuConfigItem* item = &menu_config_items[page->first_item + i];
		if (item->kind == K_PICK && item->target == T_SOUND) ++count;
	}
	return count;
}

static int sound_index_of(const MenuConfigItem* item)
{
	const MenuConfigPage* page = &menu_config_pages[MENU_PAGE_SOUND];
	int index = 0;
	for (uint8_t i = 0; i < page->item_count; ++i) {
		const MenuConfigItem* candidate = &menu_config_items[page->first_item + i];
		if (candidate->kind != K_PICK || candidate->target != T_SOUND) continue;
		if (candidate == item) return index;
		++index;
	}
	return -1;
}

static ColorId resolve_color(uint8_t c);

//--------------------------------------------------------------------+
// State
//--------------------------------------------------------------------+

#define MAX_DEPTH	4
#define VISIBLE		4		// option rows on screen
#define TITLE_H		16
#define ROW_H		12

static Settings				settings = {
	.sound = 0, .volume = 8, .brightness = 4, .idle_glow = true,
	.key_color = COL_OFF, .muted = false,
};

static MenuHooks			hooks;
static uint8_t				panel_mask;

static bool					active;
static bool					editing;
static bool					info_page;
static uint8_t				depth;
static uint8_t				stack[MAX_DEPTH];
static uint8_t				sel[MAX_DEPTH];
static uint8_t				top[MAX_DEPTH];
static uint32_t				consumed_menu_keys;

static bool					ui_dirty = true;

static const Item* current_item(void)
{
	const MenuConfigPage* page = &menu_config_pages[stack[depth]];
	return &menu_config_items[page->first_item + sel[depth]];
}

//--------------------------------------------------------------------+
// Accessors
//--------------------------------------------------------------------+

const Settings* menu_settings(void)				{ return &settings; }
uint8_t menu_sound_program(uint8_t s)
{
	uint8_t count = sound_count();
	const Item* it = count ? sound_item((uint8_t)(s % count)) : NULL;
	return it ? it->arg : 0;
}

ColorId menu_sound_color(uint8_t s)
{
	uint8_t count = sound_count();
	const Item* it = count ? sound_item((uint8_t)(s % count)) : NULL;
	return it ? resolve_color(it->color) : COL_OFF;
}

const char* menu_sound_name(uint8_t s)
{
	uint8_t count = sound_count();
	const Item* it = count ? sound_item((uint8_t)(s % count)) : NULL;
	return it ? it->name : "";
}

bool menu_active(void)							{ return active; }

void menu_set_panels(uint8_t mask)
{
	if (mask != panel_mask) {
		panel_mask = mask;
		ui_dirty = true;
	}
}

ColorId menu_key_color(void)
{
	return settings.key_color != COL_OFF ? settings.key_color : menu_sound_color(settings.sound);
}

uint8_t menu_led_scale(void)
{
	// 8 levels up to 64/255.  This is a power budget, not a taste
	// setting: 24 WS2812B-4020 at full white is well over an amp, while
	// 64/255 keeps the worst case (every key down, white) near 0.3 A
	return (uint8_t)(settings.brightness * 8);
}

static ColorId resolve_color(uint8_t c)
{
	return c == COL_SOUND ? menu_sound_color(settings.sound) : (ColorId)c;
}

ColorId menu_led_preview(void)
{
	if (!active || info_page) return COL_OFF;

	return resolve_color(current_item()->color);
}

static const MenuKeyBinding* key_binding(uint8_t page, uint8_t key)
{
	if (page >= menu_config_page_count || page >= MENU_CONFIG_MAX_PAGES) return NULL;
	const MenuConfigPage* p = &menu_config_pages[page];

	for (uint8_t i = 0; i < p->binding_count; ++i) {
		const MenuKeyBinding* binding = &menu_key_bindings[p->first_binding + i];
		if (binding->key == key) return binding;
	}
	return NULL;
}

bool menu_key_is_mapped(uint8_t key)
{
	return active && key < 24 && key_binding(stack[depth], key) != NULL;
}

ColorId menu_key_led_color(uint8_t key)
{
	if (!menu_key_is_mapped(key)) return COL_OFF;
	return resolve_color(key_binding(stack[depth], key)->color);
}

//--------------------------------------------------------------------+
// Behaviour
//--------------------------------------------------------------------+

static void changed(uint8_t what)
{
	ui_dirty = true;

	if (hooks.on_change) hooks.on_change(what);
}

void menu_init(const MenuHooks* h)
{
	if (h) hooks = *h;

	active = editing = info_page = false;
	depth = 0;
	consumed_menu_keys = 0;
	ui_dirty = true;
}

static void open_menu(void)
{
	active = true;
	editing = false;
	info_page = false;
	depth = 0;
	stack[0] = MENU_PAGE_MAIN;
	sel[0] = 0;
	top[0] = 0;
	ui_dirty = true;
}

static void close_menu(void)
{
	active = editing = info_page = false;
	ui_dirty = true;
}

static void go_back(void)
{
	editing = false;

	if (depth == 0) {
		close_menu();
	} else {
		--depth;
		ui_dirty = true;
	}
}

static void move(int delta)
{
	const MenuConfigPage* page = &menu_config_pages[stack[depth]];
	int n = page->item_count;
	if (n == 0) return;

	sel[depth] = (uint8_t)((sel[depth] + n + delta) % n);

	// keep the highlighted row on screen
	if (sel[depth] < top[depth]) {
		top[depth] = sel[depth];
	} else if (sel[depth] >= top[depth] + VISIBLE) {
		top[depth] = sel[depth] - (VISIBLE - 1);
	}

	ui_dirty = true;
}

static int value_max(uint8_t target)
{
	return target == T_VOLUME ? 10 : 8;			// T_BRIGHT: 1..8
}

static int value_min(uint8_t target)
{
	return target == T_VOLUME ? 0 : 1;
}

static void nudge(const Item* it, int delta)
{
	int lo = value_min(it->target);
	int hi = value_max(it->target);

	// clamped rather than wrapped: wrapping from full volume to silence
	// is a nasty surprise on a button that is easy to press twice
	if (it->target == T_VOLUME) {
		int v = settings.volume + delta;
		settings.volume = (uint8_t)(v < lo ? lo : v > hi ? hi : v);
		changed(CHG_VOLUME);
	} else {
		int v = settings.brightness + delta;
		settings.brightness = (uint8_t)(v < lo ? lo : v > hi ? hi : v);
		changed(CHG_LIGHTS);
	}
}

static void select_item(const Item* it)
{
	switch (it->kind) {
	case K_SUB:
		if (it->submenu < menu_config_page_count && depth + 1 < MAX_DEPTH) {
			++depth;
			stack[depth] = it->submenu;
			sel[depth] = 0;
			top[depth] = 0;

			// open a pick list on whatever is current, so the
			// highlight starts where the user already is
			if (it->submenu == MENU_PAGE_SOUND) {
				sel[depth] = settings.sound;
			} else if (it->submenu == MENU_PAGE_COLOR) {
				const MenuConfigPage* page = &menu_config_pages[MENU_PAGE_COLOR];
				for (uint8_t i = 0; i < page->item_count; ++i) {
					const Item* candidate = &menu_config_items[page->first_item + i];
					if (candidate->kind == K_PICK && candidate->target == T_COLOR &&
							candidate->arg == settings.key_color) {
						sel[depth] = i;
						break;
					}
				}
			}
			if (sel[depth] >= menu_config_pages[stack[depth]].item_count) sel[depth] = 0;
			if (sel[depth] >= VISIBLE) top[depth] = sel[depth] - (VISIBLE - 1);

			ui_dirty = true;
		}
		break;

	case K_PICK:
		if (it->target == T_SOUND) {
			int index = sound_index_of(it);
			if (index >= 0) {
				settings.sound = (uint8_t)index;
				changed(CHG_SOUND | CHG_LIGHTS);
			}
		} else if (it->target == T_COLOR) {
			settings.key_color = (ColorId)it->arg;
			changed(CHG_LIGHTS);
		}
		break;

	case K_VALUE:
		editing = true;
		ui_dirty = true;
		break;

	case K_TOGGLE:
		if (it->target == T_GLOW) {
			settings.idle_glow = !settings.idle_glow;
			changed(CHG_LIGHTS);
		}
		break;

	case K_INFO:
		info_page = true;
		ui_dirty = true;
		break;
	}
}

bool menu_key_event(uint8_t key, bool down)
{
	if (key >= 24) return false;

	uint32_t mask = 1u << key;
	if (!down) {
		if (consumed_menu_keys & mask) {
			consumed_menu_keys &= ~mask;
			return true;
		}
		return false;
	}

	if (!active) return false;

	const MenuKeyBinding* binding = key_binding(stack[depth], key);
	if (!binding) return false;

	consumed_menu_keys |= mask;
	if (info_page) {
		if (binding->action != MENU_KEY_NONE) {
			info_page = false;
			ui_dirty = true;
		}
		return true;
	}

	const Item* it = current_item();
	switch (binding->action) {
	case MENU_KEY_PREVIOUS:
		if (editing) nudge(it, -1); else move(-1);
		break;
	case MENU_KEY_NEXT:
		if (editing) nudge(it, +1); else move(+1);
		break;
	case MENU_KEY_SELECT:
		if (editing) {
			editing = false;
			ui_dirty = true;
		} else {
			select_item(it);
		}
		break;
	case MENU_KEY_BACK:
		if (editing) {
			editing = false;
			ui_dirty = true;
		} else {
			go_back();
		}
		break;
	case MENU_KEY_CLOSE:
		close_menu();
		break;
	case MENU_KEY_OPTION: {
		const MenuConfigPage* page = &menu_config_pages[stack[depth]];
		if (binding->option < page->item_count) {
			editing = false;
			sel[depth] = binding->option;
			if (sel[depth] < top[depth]) top[depth] = sel[depth];
			if (sel[depth] >= top[depth] + VISIBLE) top[depth] = sel[depth] - (VISIBLE - 1);
			select_item(current_item());
		}
		break;
	}
	case MENU_KEY_NONE:
	default:
		break;
	}
	return true;
}

void menu_button(Button b, PressKind kind)
{
	// ---- play mode --------------------------------------------------
	if (!active) {
		if (kind != PRESS_SHORT) return;

		switch (b) {
		case BTN_MENU:
			open_menu();
			break;
		case BTN_REFRESH:
			if (hooks.on_reset_i2c) hooks.on_reset_i2c();
			ui_dirty = true;
			break;
		case BTN_AUDIO:
			settings.muted = !settings.muted;
			changed(CHG_MUTE);
			break;
		default:
			break;
		}
		return;
	}

	// ---- status page: any button goes back --------------------------
	if (info_page) {
		info_page = false;
		ui_dirty = true;
		return;
	}

	const Item* it = current_item();

	// ---- editing a value --------------------------------------------
	if (editing) {
		if (b == BTN_MENU && kind == PRESS_SHORT) {
			nudge(it, +1);
		} else if (b == BTN_AUDIO && kind == PRESS_SHORT) {
			nudge(it, -1);
		} else if (b == BTN_REFRESH) {
			editing = false;
			ui_dirty = true;
		}
		return;
	}

	// ---- browsing ---------------------------------------------------
	switch (b) {
	case BTN_MENU:
		if (kind == PRESS_LONG) close_menu(); else move(+1);
		break;
	case BTN_AUDIO:
		if (kind == PRESS_SHORT) move(-1);
		break;
	case BTN_REFRESH:
		if (kind == PRESS_LONG) go_back(); else select_item(it);
		break;
	default:
		break;
	}
}

//--------------------------------------------------------------------+
// Drawing
//--------------------------------------------------------------------+

static void draw_title(const char* title)
{
	oled_fill_rect(0, 0, OLED_W, TITLE_H, true);

	// two-pixel-high text where it fits, small text for long names
	int scale = oled_text_width(title, 2) <= OLED_W - 4 ? 2 : 1;
	int w = oled_text_width(title, scale);
	int h = 7 * scale;

	oled_text((OLED_W - w) / 2, (TITLE_H - h) / 2, title, scale, true);
}

// One option row. code is the two-letter box; right is optional text
// aligned to the right edge (a value, "*", ">").
static void draw_row_at(int x, int y, int width, const char* code,
		const char* name, const char* right, bool selected)
{
	if (selected) {
		oled_fill_rect(x, y, width - 6, ROW_H, true);
		oled_fill_rect(x + 2, y + 1, 15, 10, false);
		oled_text(x + 4, y + 2, code, 1, false);
		oled_text(x + 22, y + 2, name, 1, true);
	} else {
		oled_rect(x + 2, y + 1, 15, 10, true);
		oled_text(x + 4, y + 2, code, 1, false);
		oled_text(x + 22, y + 2, name, 1, false);
	}

	if (right && *right) {
		int rx = x + width - 7 - oled_text_width(right, 1);
		oled_text(rx, y + 2, right, 1, selected);
	}
}

static void draw_row(int row, const char* code, const char* name,
		const char* right, bool selected)
{
	draw_row_at(0, TITLE_H + row * ROW_H, OLED_W, code, name, right, selected);
}

static void draw_scroll_arrows_at(int left, int top, int width, int height,
		bool more_above, bool more_below)
{
	int x = left + width - 5;

	if (more_above) {
		oled_pixel(x + 2, top + 2, true);
		oled_hline(x + 1, top + 3, 3, true);
		oled_hline(x, top + 4, 5, true);
	}
	if (more_below) {
		int y = top + height - 3;
		oled_hline(x, y - 2, 5, true);
		oled_hline(x + 1, y - 1, 3, true);
		oled_pixel(x + 2, y, true);
	}
}

static void draw_scroll_arrows(bool more_above, bool more_below)
{
	draw_scroll_arrows_at(0, TITLE_H, OLED_W, OLED_H - TITLE_H,
			more_above, more_below);
}

static bool item_is_current(const Item* it)
{
	if (it->kind != K_PICK) return false;
	if (it->target == T_SOUND) return sound_index_of(it) == settings.sound;
	if (it->target == T_COLOR) return it->arg == settings.key_color;
	return false;
}

static void draw_menu(void)
{
	const MenuConfigPage* page = &menu_config_pages[stack[depth]];

	if (page->canvas_enabled) {
		for (uint8_t i = 0; i < page->element_count; ++i) {
			const MenuDrawElement* element =
				&menu_draw_elements[page->first_element + i];
			bool on = !element->inverse;
			switch (element->kind) {
			case MENU_DRAW_TEXT:
				if (element->inverse) {
					oled_fill_rect(element->x, element->y,
							element->w, element->h, true);
				}
				oled_text(element->x, element->y, element->text,
						element->scale ? element->scale : 1, element->inverse);
				break;
			case MENU_DRAW_RECT:
				oled_rect(element->x, element->y, element->w, element->h, on);
				break;
			case MENU_DRAW_FILL:
				oled_fill_rect(element->x, element->y, element->w, element->h, on);
				break;
			case MENU_DRAW_LINE:
				oled_line(element->x, element->y,
						element->x + element->w, element->y + element->h, on);
				break;
			case MENU_DRAW_TITLE: {
				const char* title = page->title;
				int scale = element->scale ? element->scale : 1;
				if (element->w > 0 && oled_text_width(title, scale) > element->w) scale = 1;
				if (element->inverse) {
					oled_fill_rect(element->x, element->y,
							element->w, element->h, true);
				}
				int width = oled_text_width(title, scale);
				int x = element->x + (element->w > width ? (element->w - width) / 2 : 0);
				int height = 7 * scale;
				int y = element->y + (element->h > height ? (element->h - height) / 2 : 0);
				oled_text(x, y, title, scale, element->inverse);
				break;
			}
			case MENU_DRAW_OPTIONS: {
				int rows = element->h / ROW_H;
				for (int row = 0; row < rows; ++row) {
					int item_index = top[depth] + row;
					if (item_index >= page->item_count) break;
					const Item* it = &menu_config_items[page->first_item + item_index];
					char right[12] = "";
					switch (it->kind) {
					case K_SUB:
					case K_INFO:
						strcpy(right, ">");
						break;
					case K_PICK:
						if (item_is_current(it)) strcpy(right, "*");
						break;
					case K_TOGGLE:
						strcpy(right, settings.idle_glow ? "ON" : "OFF");
						break;
					case K_VALUE: {
						int value = it->target == T_VOLUME ? settings.volume * 10 : settings.brightness;
						const char* unit = it->target == T_VOLUME ? "%" : "";
						if (item_index == sel[depth] && editing) {
							snprintf(right, sizeof(right), "<%d%s>", value, unit);
						} else {
							snprintf(right, sizeof(right), "%d%s", value, unit);
						}
						break;
					}
					}
					draw_row_at(element->x, element->y + row * ROW_H,
							element->w, color_code(resolve_color(it->color)),
							it->name, right, item_index == sel[depth]);
				}
				draw_scroll_arrows_at(element->x, element->y, element->w,
						element->h, top[depth] > 0,
						top[depth] + rows < page->item_count);
				break;
			}
			case MENU_DRAW_ICON:
				switch (element->icon) {
				case MENU_ICON_NOTE:
					oled_fill_rect(element->x + 7, element->y, 2, 9, on);
					oled_line(element->x + 8, element->y + 1,
							element->x + 14, element->y - 1, on);
					oled_fill_rect(element->x + 2, element->y + 8, 6, 3, on);
					oled_fill_rect(element->x + 9, element->y + 6, 6, 3, on);
					break;
				case MENU_ICON_CHECK:
					oled_line(element->x, element->y + 5,
							element->x + 4, element->y + 9, on);
					oled_line(element->x + 4, element->y + 9,
							element->x + 12, element->y, on);
					break;
				case MENU_ICON_ARROW:
					oled_line(element->x, element->y + 5,
							element->x + 12, element->y + 5, on);
					oled_line(element->x + 7, element->y,
							element->x + 12, element->y + 5, on);
					oled_line(element->x + 12, element->y + 5,
							element->x + 7, element->y + 10, on);
					break;
				case MENU_ICON_SPEAKER:
					oled_fill_rect(element->x, element->y + 3, 4, 6, on);
					oled_line(element->x + 4, element->y + 3,
							element->x + 9, element->y, on);
					oled_line(element->x + 4, element->y + 9,
							element->x + 9, element->y + 12, on);
					oled_line(element->x + 9, element->y,
							element->x + 9, element->y + 12, on);
					break;
				default:
					break;
				}
				break;
			default:
				break;
			}
		}
		return;
	}

	draw_title(page->title);

	for (int row = 0; row < VISIBLE; ++row) {
		int i = top[depth] + row;
		if (i >= page->item_count) break;

		const Item* it = &menu_config_items[page->first_item + i];
		bool selected = (i == sel[depth]);
		char right[12] = "";

		switch (it->kind) {
		case K_SUB:
		case K_INFO:
			strcpy(right, ">");
			break;
		case K_PICK:
			if (item_is_current(it)) strcpy(right, "*");
			break;
		case K_TOGGLE:
			strcpy(right, settings.idle_glow ? "ON" : "OFF");
			break;
		case K_VALUE: {
			int v = it->target == T_VOLUME ? settings.volume * 10 : settings.brightness;
			const char* unit = it->target == T_VOLUME ? "%" : "";

			if (selected && editing) {
				snprintf(right, sizeof(right), "<%d%s>", v, unit);
			} else {
				snprintf(right, sizeof(right), "%d%s", v, unit);
			}
			break;
		}
		}

		draw_row(row, color_code(resolve_color(it->color)), it->name, right, selected);
	}

	draw_scroll_arrows(top[depth] > 0, top[depth] + VISIBLE < page->item_count);
}

static void draw_panels_page(void)
{
	draw_title("PANELS");

	for (int p = 0; p < 4; ++p) {
		char code[4];
		snprintf(code, sizeof(code), "P%d", p + 1);

		bool here = (panel_mask >> p) & 1;
		draw_row(p, code, here ? "Connected" : "Not found", here ? "OK" : "--", false);
	}
}

// Play screen: the title is the current sound, the rest is a status
// summary so the display is useful while nothing is being edited
static void draw_play(void)
{
	const char* name = menu_sound_name(settings.sound);
	draw_title(name);

	char line[24];
	int y = TITLE_H + 3;

	snprintf(line, sizeof(line), "Volume %d%%", settings.volume * 10);
	oled_text(4, y, line, 1, false);
	if (settings.muted) {
		oled_fill_rect(OLED_W - 4 - 29, y - 2, 29, 11, true);
		oled_text(OLED_W - 4 - 27, y, "MUTE", 1, true);
	}

	y += ROW_H;
	snprintf(line, sizeof(line), "Keys %s  Bright %d",
			color_code(menu_key_color()), settings.brightness);
	oled_text(4, y, line, 1, false);

	y += ROW_H;
	snprintf(line, sizeof(line), "Panels %c %c %c %c",
			(panel_mask & 1) ? '1' : '-', (panel_mask & 2) ? '2' : '-',
			(panel_mask & 4) ? '3' : '-', (panel_mask & 8) ? '4' : '-');
	oled_text(4, y, line, 1, false);

	oled_text(4, OLED_H - 9, "MENU = options", 1, false);
}

void menu_redraw(void)
{
	ui_dirty = true;
}

void menu_render(void)
{
	if (!ui_dirty) return;
	ui_dirty = false;

	oled_clear();

	if (!active) {
		draw_play();
	} else if (info_page) {
		draw_panels_page();
	} else {
		draw_menu();
	}

	// compares against what the display already shows, so a redraw that
	// came out the same as before sends nothing
	oled_commit();
}
