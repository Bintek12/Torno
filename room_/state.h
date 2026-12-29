#ifndef STATE_H
#define STATE_H

#include <stdint.h>

typedef enum { MODE_AUTO = 0, MODE_MANUAL = 1 } mode_t;

/* Bits de ui_dirty */
#define DIRTY_TEMP_INT      (1u << 0)
#define DIRTY_TEMP_EXT      (1u << 1)
#define DIRTY_RAIN          (1u << 2)
#define DIRTY_DOOR          (1u << 3)
#define DIRTY_WINDOW        (1u << 4)
#define DIRTY_PRESENCE      (1u << 5)
#define DIRTY_FAN           (1u << 6)
#define DIRTY_CURTAIN       (1u << 7)
#define DIRTY_LIGHT         (1u << 8)
#define DIRTY_MODE          (1u << 9)

typedef struct {
    int16_t  temp_int_x10;   /* °C * 10 (235 = 23.5 °C) */
    int16_t  temp_ext_x10;
    uint8_t  rain;
    uint8_t  door_open;
    uint8_t  window_open;
    uint8_t  presence;

    uint8_t  fan_on;
    uint8_t  curtains_on;
    uint8_t  light_on;

    mode_t   mode;
    uint8_t  fault;

    uint16_t ui_dirty;

    uint32_t last_presence_ms;
    uint32_t last_touch_ms;
} app_state_t;

extern app_state_t g_state;

void state_init(void);

#endif