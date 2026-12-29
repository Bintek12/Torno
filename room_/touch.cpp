
#include "touch.h"
#include "screens.h"
#include "state.h"
#include "hal.h"
#include "classAD7843.h"
#include <avr/eeprom.h>
#include "config.h"
#include "UTFT.h"
#include <util/delay.h>

/* ===== Definición única de la calibración activa ===== */
uint16_t g_xmin = TOUCH_DEF_XMIN;
uint16_t g_xmax = TOUCH_DEF_XMAX;
uint16_t g_ymin = TOUCH_DEF_YMIN;
uint16_t g_ymax = TOUCH_DEF_YMAX;

/* ===== Scan (tu código, sin cambios en la lógica) ===== */
static uint8_t last_pressed = 0;
static int16_t last_tx = 0, last_ty = 0;

/* ===== Carga desde EEPROM ===== */
uint8_t touch_cal_load(void)
{
	if (eeprom_read_word((uint16_t *)EE_MAGIC) != EE_MAGIC_VAL) {
		return 0;            /* EEPROM virgen: quedan los defaults de config.h */
	}
	g_xmin = eeprom_read_word((uint16_t *)EE_X_MIN);
	g_xmax = eeprom_read_word((uint16_t *)EE_X_MAX);
	g_ymin = eeprom_read_word((uint16_t *)EE_Y_MIN);
	g_ymax = eeprom_read_word((uint16_t *)EE_Y_MAX);
	return 1;
}

void touch_scan(void)
{
	uint16_t rx = Tactil.TCGetX();
	uint16_t ry = Tactil.TCGetY();
	uint8_t pressed = Tactil.raw_valid(rx, ry) ? 1 : 0;

	/* Guard por si la calibración quedó a 0 (EEPROM virgen + defaults borrados) */
	uint16_t dx = (g_xmax > g_xmin) ? (g_xmax - g_xmin) : 1;
	uint16_t dy = (g_ymax > g_ymin) ? (g_ymax - g_ymin) : 1;

	if (pressed && !last_pressed) {
		int16_t tx = (int16_t)(((int32_t)(rx - g_xmin) * 239) / dx);
		int16_t ty = (int16_t)(((int32_t)(ry - g_ymin) * 319) / dy);
		if (tx < 0) tx = 0; if (tx > 239) tx = 239;
		if (ty < 0) ty = 0; if (ty > 319) ty = 319;

		last_tx = tx; last_ty = ty;
		g_state.last_touch_ms = millis();

		if (g_screen && g_screen->on_touch) {
			g_screen->on_touch(tx, ty, TOUCH_PRESS);
		}
	}
	else if (!pressed && last_pressed) {
		if (g_screen && g_screen->on_touch) {
			g_screen->on_touch(last_tx, last_ty, TOUCH_RELEASE);
		}
	}
	last_pressed = pressed;
}

void touch_calibrate(void)
{
	static const uint16_t cx[4] = { 20, 220,  20, 220 };
	static const uint16_t cy[4] = { 20,  20, 300, 300 };
	uint16_t rawX[4], rawY[4];

	display.clrScr();
	display.setFont(font8x12);
	display.setColor(VGA_YELLOW);
	display.setBackColor(VGA_BLACK);
	display.print("CAL TOUCH",30, 130);
	display.print("Toca los 4 puntos",30, 160);

	for (uint8_t i = 0; i < 4; i++) {
		display.setColor(0xF800);
		display.fillCircle(cx[i], cy[i], 10);        /* cruz roja */

		/* Esperar toque válido con timeout de ~30 s */
		uint32_t t0 = millis();
		uint16_t rx, ry;
		for (;;) {
			rx = Tactil.TCGetX();
			ry = Tactil.TCGetY();
			if (Tactil.raw_valid(rx, ry)) break;
			if ((millis() - t0) > 30000UL) {
				display.print("TIMEOUT",30, 220);
				while (1) {}     /* bloqueo controlado: pide reset */
			}
			_delay_ms(10);
		}

		/* Promediar 8 muestras */
		uint32_t sx = 0, sy = 0;
		for (uint8_t k = 0; k < 8; k++) {
			sx += Tactil.TCGetX();
			sy += Tactil.TCGetY();
			_delay_ms(20);
		}
		rawX[i] = sx / 8;
		rawY[i] = sy / 8;

		/* Esperar a soltar */
		while (Tactil.raw_valid(Tactil.TCGetX(), Tactil.TCGetY())) {
			_delay_ms(5);
		}
        display.setColor (0x0000);
		display.drawRect(cx[i] - 10, cy[i] - 10, 20, 20);
	}

	/* Calcular min/max detectando inversión de ejes */
	uint16_t xmin, xmax, ymin, ymax;
	if (rawX[0] < rawX[1]) { xmin = rawX[0]; xmax = rawX[1]; }
	else                   { xmin = rawX[1]; xmax = rawX[0]; }
	if (rawY[0] < rawY[2]) { ymin = rawY[0]; ymax = rawY[2]; }
	else                   { ymin = rawY[2]; ymax = rawY[0]; }

	/* Validación de cordura: rango típico AD7843 ~200..3800 */
	if ((xmax - xmin) < 500 || (ymax - ymin) < 500) {
		display.print( "CAL MALA", 30, 220);
		while (1) {}          /* no guardar valores corruptos */
	}

	/* Guardar en EEPROM */
	eeprom_update_word((uint16_t *)EE_X_MIN, xmin);
	eeprom_update_word((uint16_t *)EE_X_MAX, xmax);
	eeprom_update_word((uint16_t *)EE_Y_MIN, ymin);
	eeprom_update_word((uint16_t *)EE_Y_MAX, ymax);
	eeprom_update_word((uint16_t *)EE_MAGIC, EE_MAGIC_VAL);

	/* Actualizar la copia en RAM para que touch_scan() la use ya */
	g_xmin = xmin; g_xmax = xmax;
	g_ymin = ymin; g_ymax = ymax;

	display.print("OK",100, 220);
	_delay_ms(800);
}

/*
Dentro: 
leer AD7843 por SPIC, validar rango, mapear con g_xmin/xmax/ymin/ymax, 

detectar transición press/release con debounce, y en PRESS despachar a la tabla de zonas (las 5 que ya definimos). 
Cuando el usuario toca en MANUAL, 
 on_tap_* deben hacer g_state.fan_on = !g_state.fan_on; 
 hal_set_fan(g_state.fan_on);
  g_state.ui_dirty |= DIRTY_FAN;
  . Cuando toca AUTO/MAN, hace 
  g_state.mode ^= 1; 
  g_state.ui_dirty |= DIRTY_MODE;

*/
