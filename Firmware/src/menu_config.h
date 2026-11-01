#pragma once

#include <stdint.h>

#include "colors.h"

typedef enum {
	MENU_ITEM_SUB,
	MENU_ITEM_PICK,
	MENU_ITEM_VALUE,
	MENU_ITEM_TOGGLE,
	MENU_ITEM_INFO
} MenuItemKind;

typedef enum {
	MENU_TARGET_NONE,
	MENU_TARGET_SOUND,
	MENU_TARGET_COLOR,
	MENU_TARGET_VOLUME,
	MENU_TARGET_BRIGHTNESS,
	MENU_TARGET_GLOW
} MenuTarget;

typedef enum {
	MENU_KEY_NONE,
	MENU_KEY_PREVIOUS,
	MENU_KEY_NEXT,
	MENU_KEY_SELECT,
	MENU_KEY_BACK,
	MENU_KEY_CLOSE,
	MENU_KEY_OPTION
} MenuKeyAction;

typedef enum {
	MENU_DRAW_TEXT,
	MENU_DRAW_RECT,
	MENU_DRAW_FILL,
	MENU_DRAW_LINE,
	MENU_DRAW_TITLE,
	MENU_DRAW_OPTIONS,
	MENU_DRAW_ICON
} MenuDrawKind;

typedef enum {
	MENU_ICON_NOTE,
	MENU_ICON_CHECK,
	MENU_ICON_ARROW,
	MENU_ICON_SPEAKER
} MenuIcon;

typedef struct {
	uint8_t kind;
	uint8_t x;
	uint8_t y;
	uint8_t w;
	uint8_t h;
	uint8_t scale;
	uint8_t inverse;
	uint8_t item;
	uint8_t icon;
	const char* text;
} MenuDrawElement;

typedef struct {
	const char* name;
	uint8_t color;
	uint8_t kind;
	uint8_t target;
	uint8_t arg;
	uint8_t submenu;
} MenuConfigItem;

typedef struct {
	const char* title;
	uint8_t first_item;
	uint8_t item_count;
	uint8_t first_binding;
	uint8_t binding_count;
	uint8_t first_element;
	uint8_t element_count;
	uint8_t canvas_enabled;
} MenuConfigPage;

typedef struct {
	uint8_t page;
	uint8_t key;
	uint8_t action;
	uint8_t option;
	uint8_t color;
} MenuKeyBinding;

enum {
	MENU_PAGE_MAIN,
	MENU_PAGE_SOUND,
	MENU_PAGE_LIGHTS,
	MENU_PAGE_COLOR,
	MENU_PAGE_RESERVED_COUNT,
	MENU_CONFIG_MAX_PAGES = 16
};

extern const MenuConfigPage menu_config_pages[MENU_CONFIG_MAX_PAGES];
extern const uint8_t menu_config_page_count;
extern const MenuConfigItem menu_config_items[];
extern const uint8_t menu_config_item_count;
extern const MenuKeyBinding menu_key_bindings[];
extern const uint8_t menu_key_binding_count;
extern const MenuDrawElement menu_draw_elements[];
extern const uint8_t menu_draw_element_count;
