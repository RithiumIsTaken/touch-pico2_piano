#include "colors.h"

static const struct {
	const char*	code;
	const char*	name;
	uint32_t	rgb;
} palette[COL_COUNT] = {
	[COL_OFF]		= { "--", "Off",		0x000000 },
	[COL_RED]		= { "RD", "Red",		0xff0000 },
	[COL_ORANGE]	= { "OR", "Orange",		0xff5000 },
	[COL_YELLOW]	= { "YL", "Yellow",		0xffc800 },
	[COL_GREEN]		= { "GN", "Green",		0x00ff00 },
	[COL_CYAN]		= { "CY", "Cyan",		0x00ffff },
	[COL_BLUE]		= { "BL", "Blue",		0x0000ff },
	[COL_MAGENTA]	= { "MG", "Magenta",	0xff00ff },
	[COL_WHITE]		= { "WH", "White",		0xffffff },
};

const char* color_code(ColorId c)
{
	return palette[c < COL_COUNT ? c : COL_OFF].code;
}

const char* color_name(ColorId c)
{
	return palette[c < COL_COUNT ? c : COL_OFF].name;
}

uint32_t color_rgb(ColorId c)
{
	return palette[c < COL_COUNT ? c : COL_OFF].rgb;
}
