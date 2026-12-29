#include <string.h>
#include "state.h"

app_state_t g_state;

void state_init(void)
{
    memset(&g_state, 0, sizeof(g_state));
    g_state.mode = MODE_AUTO;
    g_state.ui_dirty = 0xFFFF;   /* forzar repintado inicial */
}