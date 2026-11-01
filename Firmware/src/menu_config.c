#include "menu_config.h"

/*
MENU_CONFIG_DATA_BEGIN
{
  "version": 1,
  "pages": [
    {
      "id": "main",
      "role": "main",
      "title": "MAIN MENU",
      "items": [
        {
          "name": "Sound",
          "color": "blue",
          "kind": "submenu",
          "target": "none",
          "arg": 0,
          "submenu": "sound"
        },
        {
          "name": "Volume",
          "color": "green",
          "kind": "value",
          "target": "volume",
          "arg": 0
        },
        {
          "name": "Lights",
          "color": "yellow",
          "kind": "submenu",
          "target": "none",
          "arg": 0,
          "submenu": "lights"
        },
        {
          "name": "Panels",
          "color": "cyan",
          "kind": "info",
          "target": "none",
          "arg": 0
        }
      ],
      "bindings": [
        {
          "key": 0,
          "action": "option",
          "option": 0,
          "color": "blue"
        },
        {
          "key": 1,
          "action": "option",
          "option": 1,
          "color": "green"
        },
        {
          "key": 2,
          "action": "option",
          "option": 2,
          "color": "yellow"
        },
        {
          "key": 3,
          "action": "option",
          "option": 3,
          "color": "cyan"
        },
        {
          "key": 19,
          "action": "previous",
          "option": 0,
          "color": "blue"
        },
        {
          "key": 21,
          "action": "next",
          "option": 0,
          "color": "red"
        },
        {
          "key": 22,
          "action": "back",
          "option": 0,
          "color": "orange"
        },
        {
          "key": 23,
          "action": "select",
          "option": 0,
          "color": "green"
        }
      ],
      "canvasEnabled": false,
      "elements": [
        {
          "kind": "title",
          "x": 0,
          "y": 2,
          "w": 128,
          "h": 12,
          "scale": 2,
          "inverse": true,
          "item": 0,
          "icon": "note",
          "text": ""
        },
        {
          "kind": "options",
          "x": 0,
          "y": 16,
          "w": 128,
          "h": 48,
          "scale": 1,
          "inverse": false,
          "item": 0,
          "icon": "note",
          "text": ""
        }
      ]
    },
    {
      "id": "sound",
      "role": "sound",
      "title": "SOUND",
      "items": [
        {
          "name": "Grand Piano",
          "color": "blue",
          "kind": "pick",
          "target": "sound",
          "arg": 0
        },
        {
          "name": "E.Piano",
          "color": "cyan",
          "kind": "pick",
          "target": "sound",
          "arg": 4
        },
        {
          "name": "Harpsichord",
          "color": "yellow",
          "kind": "pick",
          "target": "sound",
          "arg": 6
        },
        {
          "name": "Organ",
          "color": "orange",
          "kind": "pick",
          "target": "sound",
          "arg": 16
        },
        {
          "name": "Nylon Guitar",
          "color": "green",
          "kind": "pick",
          "target": "sound",
          "arg": 24
        },
        {
          "name": "Strings",
          "color": "magenta",
          "kind": "pick",
          "target": "sound",
          "arg": 48
        },
        {
          "name": "Synth Lead",
          "color": "red",
          "kind": "pick",
          "target": "sound",
          "arg": 81
        },
        {
          "name": "Synth Pad",
          "color": "white",
          "kind": "pick",
          "target": "sound",
          "arg": 88
        }
      ],
      "bindings": [
        {
          "key": 17,
          "action": "previous",
          "option": 0,
          "color": "blue"
        },
        {
          "key": 19,
          "action": "next",
          "option": 0,
          "color": "red"
        },
        {
          "key": 21,
          "action": "back",
          "option": 0,
          "color": "orange"
        },
        {
          "key": 23,
          "action": "select",
          "option": 0,
          "color": "green"
        }
      ],
      "canvasEnabled": false,
      "elements": [
        {
          "kind": "title",
          "x": 0,
          "y": 2,
          "w": 128,
          "h": 12,
          "scale": 2,
          "inverse": true,
          "item": 0,
          "icon": "note",
          "text": ""
        },
        {
          "kind": "options",
          "x": 0,
          "y": 16,
          "w": 128,
          "h": 48,
          "scale": 1,
          "inverse": false,
          "item": 0,
          "icon": "note",
          "text": ""
        }
      ]
    },
    {
      "id": "lights",
      "role": "lights",
      "title": "LIGHTS",
      "items": [
        {
          "name": "Brightness",
          "color": "white",
          "kind": "value",
          "target": "brightness",
          "arg": 0
        },
        {
          "name": "Idle glow",
          "color": "orange",
          "kind": "toggle",
          "target": "glow",
          "arg": 0
        },
        {
          "name": "Key color",
          "color": "magenta",
          "kind": "submenu",
          "target": "none",
          "arg": 0,
          "submenu": "color"
        }
      ],
      "bindings": [
        {
          "key": 19,
          "action": "previous",
          "option": 0,
          "color": "blue"
        },
        {
          "key": 21,
          "action": "next",
          "option": 0,
          "color": "red"
        },
        {
          "key": 22,
          "action": "back",
          "option": 0,
          "color": "orange"
        },
        {
          "key": 23,
          "action": "select",
          "option": 0,
          "color": "green"
        }
      ],
      "canvasEnabled": false,
      "elements": [
        {
          "kind": "title",
          "x": 0,
          "y": 2,
          "w": 128,
          "h": 12,
          "scale": 2,
          "inverse": true,
          "item": 0,
          "icon": "note",
          "text": ""
        },
        {
          "kind": "options",
          "x": 0,
          "y": 16,
          "w": 128,
          "h": 48,
          "scale": 1,
          "inverse": false,
          "item": 0,
          "icon": "note",
          "text": ""
        }
      ]
    },
    {
      "id": "color",
      "role": "color",
      "title": "COLOR",
      "items": [
        {
          "name": "Auto",
          "color": "auto",
          "kind": "pick",
          "target": "color",
          "arg": 0
        },
        {
          "name": "Red",
          "color": "red",
          "kind": "pick",
          "target": "color",
          "arg": 1
        },
        {
          "name": "Orange",
          "color": "orange",
          "kind": "pick",
          "target": "color",
          "arg": 2
        },
        {
          "name": "Yellow",
          "color": "yellow",
          "kind": "pick",
          "target": "color",
          "arg": 3
        },
        {
          "name": "Green",
          "color": "green",
          "kind": "pick",
          "target": "color",
          "arg": 4
        },
        {
          "name": "Cyan",
          "color": "cyan",
          "kind": "pick",
          "target": "color",
          "arg": 5
        },
        {
          "name": "Blue",
          "color": "blue",
          "kind": "pick",
          "target": "color",
          "arg": 6
        },
        {
          "name": "Magenta",
          "color": "magenta",
          "kind": "pick",
          "target": "color",
          "arg": 7
        },
        {
          "name": "White",
          "color": "white",
          "kind": "pick",
          "target": "color",
          "arg": 8
        }
      ],
      "bindings": [
        {
          "key": 19,
          "action": "previous",
          "option": 0,
          "color": "blue"
        },
        {
          "key": 21,
          "action": "next",
          "option": 0,
          "color": "red"
        },
        {
          "key": 22,
          "action": "back",
          "option": 0,
          "color": "orange"
        },
        {
          "key": 23,
          "action": "select",
          "option": 0,
          "color": "green"
        }
      ],
      "canvasEnabled": false,
      "elements": [
        {
          "kind": "title",
          "x": 0,
          "y": 2,
          "w": 128,
          "h": 12,
          "scale": 2,
          "inverse": true,
          "item": 0,
          "icon": "note",
          "text": ""
        },
        {
          "kind": "options",
          "x": 0,
          "y": 16,
          "w": 128,
          "h": 48,
          "scale": 1,
          "inverse": false,
          "item": 0,
          "icon": "note",
          "text": ""
        }
      ]
    }
  ]
}
MENU_CONFIG_DATA_END
*/

const MenuConfigPage menu_config_pages[MENU_CONFIG_MAX_PAGES] = {
	[0] = { "MAIN MENU", 0, 4, 0, 8, 0, 2, 0 },
	[1] = { "SOUND", 4, 8, 8, 4, 2, 2, 0 },
	[2] = { "LIGHTS", 12, 3, 12, 4, 4, 2, 0 },
	[3] = { "COLOR", 15, 9, 16, 4, 6, 2, 0 }
};
const uint8_t menu_config_page_count = 4;

const MenuConfigItem menu_config_items[] = {
	{ "Sound", COL_BLUE, MENU_ITEM_SUB, MENU_TARGET_NONE, 0, 1 },
	{ "Volume", COL_GREEN, MENU_ITEM_VALUE, MENU_TARGET_VOLUME, 0, 0 },
	{ "Lights", COL_YELLOW, MENU_ITEM_SUB, MENU_TARGET_NONE, 0, 2 },
	{ "Panels", COL_CYAN, MENU_ITEM_INFO, MENU_TARGET_NONE, 0, 0 },
	{ "Grand Piano", COL_BLUE, MENU_ITEM_PICK, MENU_TARGET_SOUND, 0, 0 },
	{ "E.Piano", COL_CYAN, MENU_ITEM_PICK, MENU_TARGET_SOUND, 4, 0 },
	{ "Harpsichord", COL_YELLOW, MENU_ITEM_PICK, MENU_TARGET_SOUND, 6, 0 },
	{ "Organ", COL_ORANGE, MENU_ITEM_PICK, MENU_TARGET_SOUND, 16, 0 },
	{ "Nylon Guitar", COL_GREEN, MENU_ITEM_PICK, MENU_TARGET_SOUND, 24, 0 },
	{ "Strings", COL_MAGENTA, MENU_ITEM_PICK, MENU_TARGET_SOUND, 48, 0 },
	{ "Synth Lead", COL_RED, MENU_ITEM_PICK, MENU_TARGET_SOUND, 81, 0 },
	{ "Synth Pad", COL_WHITE, MENU_ITEM_PICK, MENU_TARGET_SOUND, 88, 0 },
	{ "Brightness", COL_WHITE, MENU_ITEM_VALUE, MENU_TARGET_BRIGHTNESS, 0, 0 },
	{ "Idle glow", COL_ORANGE, MENU_ITEM_TOGGLE, MENU_TARGET_GLOW, 0, 0 },
	{ "Key color", COL_MAGENTA, MENU_ITEM_SUB, MENU_TARGET_NONE, 0, 3 },
	{ "Auto", COL_COUNT, MENU_ITEM_PICK, MENU_TARGET_COLOR, 0, 0 },
	{ "Red", COL_RED, MENU_ITEM_PICK, MENU_TARGET_COLOR, 1, 0 },
	{ "Orange", COL_ORANGE, MENU_ITEM_PICK, MENU_TARGET_COLOR, 2, 0 },
	{ "Yellow", COL_YELLOW, MENU_ITEM_PICK, MENU_TARGET_COLOR, 3, 0 },
	{ "Green", COL_GREEN, MENU_ITEM_PICK, MENU_TARGET_COLOR, 4, 0 },
	{ "Cyan", COL_CYAN, MENU_ITEM_PICK, MENU_TARGET_COLOR, 5, 0 },
	{ "Blue", COL_BLUE, MENU_ITEM_PICK, MENU_TARGET_COLOR, 6, 0 },
	{ "Magenta", COL_MAGENTA, MENU_ITEM_PICK, MENU_TARGET_COLOR, 7, 0 },
	{ "White", COL_WHITE, MENU_ITEM_PICK, MENU_TARGET_COLOR, 8, 0 }
};
const uint8_t menu_config_item_count = 24;

const MenuKeyBinding menu_key_bindings[] = {
	{ 0, 0, MENU_KEY_OPTION, 0, COL_BLUE },
	{ 0, 1, MENU_KEY_OPTION, 1, COL_GREEN },
	{ 0, 2, MENU_KEY_OPTION, 2, COL_YELLOW },
	{ 0, 3, MENU_KEY_OPTION, 3, COL_CYAN },
	{ 0, 19, MENU_KEY_PREVIOUS, 0, COL_BLUE },
	{ 0, 21, MENU_KEY_NEXT, 0, COL_RED },
	{ 0, 22, MENU_KEY_BACK, 0, COL_ORANGE },
	{ 0, 23, MENU_KEY_SELECT, 0, COL_GREEN },
	{ 1, 17, MENU_KEY_PREVIOUS, 0, COL_BLUE },
	{ 1, 19, MENU_KEY_NEXT, 0, COL_RED },
	{ 1, 21, MENU_KEY_BACK, 0, COL_ORANGE },
	{ 1, 23, MENU_KEY_SELECT, 0, COL_GREEN },
	{ 2, 19, MENU_KEY_PREVIOUS, 0, COL_BLUE },
	{ 2, 21, MENU_KEY_NEXT, 0, COL_RED },
	{ 2, 22, MENU_KEY_BACK, 0, COL_ORANGE },
	{ 2, 23, MENU_KEY_SELECT, 0, COL_GREEN },
	{ 3, 19, MENU_KEY_PREVIOUS, 0, COL_BLUE },
	{ 3, 21, MENU_KEY_NEXT, 0, COL_RED },
	{ 3, 22, MENU_KEY_BACK, 0, COL_ORANGE },
	{ 3, 23, MENU_KEY_SELECT, 0, COL_GREEN }
};
const uint8_t menu_key_binding_count = 20;

const MenuDrawElement menu_draw_elements[] = {
	{ MENU_DRAW_TITLE, 0, 2, 128, 12, 2, 1, 0, MENU_ICON_NOTE, "" },
	{ MENU_DRAW_OPTIONS, 0, 16, 128, 48, 1, 0, 0, MENU_ICON_NOTE, "" },
	{ MENU_DRAW_TITLE, 0, 2, 128, 12, 2, 1, 0, MENU_ICON_NOTE, "" },
	{ MENU_DRAW_OPTIONS, 0, 16, 128, 48, 1, 0, 0, MENU_ICON_NOTE, "" },
	{ MENU_DRAW_TITLE, 0, 2, 128, 12, 2, 1, 0, MENU_ICON_NOTE, "" },
	{ MENU_DRAW_OPTIONS, 0, 16, 128, 48, 1, 0, 0, MENU_ICON_NOTE, "" },
	{ MENU_DRAW_TITLE, 0, 2, 128, 12, 2, 1, 0, MENU_ICON_NOTE, "" },
	{ MENU_DRAW_OPTIONS, 0, 16, 128, 48, 1, 0, 0, MENU_ICON_NOTE, "" }
};
const uint8_t menu_draw_element_count = 8;
