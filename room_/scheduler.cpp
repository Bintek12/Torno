#include "screens.h"
#include "scheduler.h"
#include "config.h"
#include "state.h"
#include "hal.h"
#include "touch.h"

/* Prototipos de módulos externos que debes implementar: */
void touch_scan(void);       /* en touch.c  */
void ui_process_dirty(void); /* en ui.c     */

/* ============ Tabla de tareas ============ */
typedef struct {
    uint32_t period_ms;
    uint32_t last_ms;
    void   (*run)(void);
    uint8_t  enabled;
} task_t;

#define MAX_TASKS 8
static task_t tasks[MAX_TASKS];
static uint8_t task_count = 0;

static void add_task(uint32_t period, void (*fn)(void)){
    if (task_count >= MAX_TASKS) return;
    tasks[task_count].period_ms = period;
    tasks[task_count].last_ms   = 0;
    tasks[task_count].run       = fn;
    tasks[task_count].enabled   = 1;
    task_count++;
}

/* ============ Implementación de las 6 tareas ============ */

static void task_screen_tick(void){
	if (g_screen && g_screen->tick) g_screen->tick();
}

static void task_touch_scan(void){
    touch_scan();
}

static void task_ui_update(void){
    ui_process_dirty();
}

static void task_sensors_dig(void){
    uint8_t r = hal_read_rain();
    uint8_t d = hal_read_door();
    uint8_t w = hal_read_window();
    uint8_t p = hal_read_presence();

    if (r != g_state.rain) {
        g_state.rain = r;
        g_state.ui_dirty |= DIRTY_RAIN;
    }
    if (d != g_state.door_open) {
        g_state.door_open = d;
        g_state.ui_dirty |= DIRTY_DOOR;
    }
    if (w != g_state.window_open) {
        g_state.window_open = w;
        g_state.ui_dirty |= DIRTY_WINDOW;
    }
    if (p != g_state.presence) {
        g_state.presence = p;
        g_state.ui_dirty |= DIRTY_PRESENCE;
        if (p) g_state.last_presence_ms = millis();
    }
}

static void task_sensors_ana(void){
    uint16_t raw_int = hal_adc_read(TEMP_INT_CH);
    uint16_t raw_ext = hal_adc_read(TEMP_EXT_CH);

    int16_t ti = (int16_t)(hal_adc_to_celsius(raw_int) * 10.0f + 0.5f);
    int16_t te = (int16_t)(hal_adc_to_celsius(raw_ext) * 10.0f + 0.5f);

    if (ti != g_state.temp_int_x10) {
        g_state.temp_int_x10 = ti;
        g_state.ui_dirty |= DIRTY_TEMP_INT;
    }
    if (te != g_state.temp_ext_x10) {
        g_state.temp_ext_x10 = te;
        g_state.ui_dirty |= DIRTY_TEMP_EXT;
    }
}

static void task_control_auto(void){
    if (g_state.mode != MODE_AUTO) return;

    /* ----- Ventilador: histéresis por temperatura interior ----- */
    float ti = (float)g_state.temp_int_x10 / 10.0f;
    if (!g_state.fan_on && ti > TEMP_FAN_ON) {
        g_state.fan_on = 1;
        hal_set_fan(1);
        g_state.ui_dirty |= DIRTY_FAN;
    } else if (g_state.fan_on && ti < TEMP_FAN_OFF) {
        g_state.fan_on = 0;
        hal_set_fan(0);
        g_state.ui_dirty |= DIRTY_FAN;
    }

    /* ----- Cortinas: lluvia cierra, presencia+seco abre ----- */
    if (g_state.rain && !g_state.curtains_on) {
        g_state.curtains_on = 1;
        hal_set_curtains(1);
        g_state.ui_dirty |= DIRTY_CURTAIN;
    } else if (!g_state.rain && g_state.presence && g_state.curtains_on) {
        g_state.curtains_on = 0;
        hal_set_curtains(0);
        g_state.ui_dirty |= DIRTY_CURTAIN;
    }

    /* ----- Luz: presencia enciende, ausencia + timeout apaga ----- */
    uint32_t now = millis();
    if (g_state.presence && !g_state.light_on) {
        g_state.light_on = 1;
        hal_set_light(1);
        g_state.ui_dirty |= DIRTY_LIGHT;
    } else if (!g_state.presence && g_state.light_on) {
        if ((now - g_state.last_presence_ms) > LUZ_TIMEOUT_MS) {
            g_state.light_on = 0;
            hal_set_light(0);
            g_state.ui_dirty |= DIRTY_LIGHT;
        }
    }
}

static void task_heartbeat(void){
    hal_wdt_kick();
    /* TODO: parpadeo LED de estado, log UART, etc. */
}


void scheduler_tick(uint32_t now){
    for (uint8_t i = 0; i < task_count; i++) {
        if (!tasks[i].enabled) continue;
        if ((uint32_t)(now - tasks[i].last_ms) >= tasks[i].period_ms) {
            tasks[i].last_ms = now;
            tasks[i].run();
        }
    }
}


/* ============ API pública ============ */
void scheduler_init(void){
	task_count = 0;
	add_task(PERIOD_TOUCH_MS,         task_touch_scan);
	add_task(PERIOD_UI_MS,            task_ui_update);
	add_task(PERIOD_SCREEN_TICK_MS,   task_screen_tick);   /* ← nueva */
	add_task(PERIOD_SENS_DIG_MS,      task_sensors_dig);
	add_task(PERIOD_SENS_ANA_MS,      task_sensors_ana);
	add_task(PERIOD_CONTROL_MS,       task_control_auto);
	add_task(PERIOD_HEARTBEAT_MS,     task_heartbeat);
}