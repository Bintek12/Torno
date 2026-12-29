#include "screens.h"

const screen_t *g_screen = 0;

void screen_switch(const screen_t *next)
{
	if (!next) return;
	if (g_screen && g_screen->exit) g_screen->exit();
	g_screen = next;
	if (g_screen && g_screen->enter) g_screen->enter();
}