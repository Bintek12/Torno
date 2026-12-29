#ifndef TOUCH_H
#define TOUCH_H

#include <stdint.h>

/* Calibracion activa (raw AD7843 ? pantalla 240×320).
 * Se cargan en touch_cal_load() desde EEPROM. */
extern uint16_t g_xmin, g_xmax, g_ymin, g_ymax;

/* Lee EEPROM y rellena las g_*; si no hay calibración previa, deja los defaults. */
uint8_t touch_cal_load(void);    /* 1 = calibrado, 0 = sin calibrar */

void touch_calibrate(void);
/* Escanea el AD7843 y despacha el evento a g_screen->on_touch(). */
void touch_scan(void);

#endif