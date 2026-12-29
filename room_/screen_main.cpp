#include "screens.h"
#include "state.h"
#include "hal.h"
#include "ui.h"       /* ui_initial_paint, ui_process_dirty, ui_draw_* */
#include "UTFT.h"  /* display_draw_background, display_clear */

/* ---------- Tabla de zonas tactiles ---------- */
typedef struct {
    uint16_t x, y, w, h;
    void (*on_tap)(void);
} zone_t;

static void on_tap_mode(void);
static void on_tap_fan(void);
static void on_tap_curtains(void);
static void on_tap_light(void);

static const zone_t zones[] = {
    {180,   4,  58, 24, on_tap_mode},
    {  4, 186, 232, 38, on_tap_fan},
    {  4, 230, 232, 38, on_tap_curtains},
    {  4, 274, 232, 38, on_tap_light},
};
#define ZONE_COUNT (sizeof(zones)/sizeof(zones[0]))

/* ---------- Handlers de tap ---------- */
static void on_tap_mode(void)
{
    g_state.mode = (g_state.mode == MODE_AUTO) ? MODE_MANUAL : MODE_AUTO;
    g_state.ui_dirty |= DIRTY_MODE;
}

static void on_tap_fan(void)
{
    g_state.fan_on ^= 1;
    hal_set_fan(g_state.fan_on);
    g_state.ui_dirty |= DIRTY_FAN;
}

static void on_tap_curtains(void)
{
    g_state.curtains_on ^= 1;
    hal_set_curtains(g_state.curtains_on);
    g_state.ui_dirty |= DIRTY_CURTAIN;
}

static void on_tap_light(void)
{
    g_state.light_on ^= 1;
    hal_set_light(g_state.light_on);
    g_state.ui_dirty |= DIRTY_LIGHT;
}

/* ---------- Callbacks de la pantalla ---------- */
static void main_enter(void)
{
    /* Repinta fondo + placeholders; limpia dirty acumulados mientras
       estábamos en otra pantalla. */
    //display_draw_background();
    ui_initial_paint();
    g_state.ui_dirty = 0;
}

static void main_tick(void)
{
    /* Nada periódico propio de esta pantalla por ahora.
       El refresco de widgets lo hace ui_process_dirty() en su tarea. */
}

static void main_on_touch(int16_t x, int16_t y, uint8_t kind)
{
    if (kind != TOUCH_PRESS) return;

    for (uint8_t i = 0; i < ZONE_COUNT; i++) {
        const zone_t *z = &zones[i];
        if (x >= z->x && x < (z->x + z->w) &&
            y >= z->y && y < (z->y + z->h)) {
            if (z->on_tap) z->on_tap();
            return;
        }
    }
}

static void main_exit(void)
{
    /* Nada que limpiar; la siguiente pantalla dibujará su fondo */
}

/* ---------- Instancia exportada (const ? vive en flash) ---------- */
const screen_t screen_main = {
    .name     = "main",
    .enter    = main_enter,
    .tick     = main_tick,
    .on_touch = main_on_touch,
    .exit     = main_exit,
};