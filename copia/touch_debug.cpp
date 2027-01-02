#include <avr/io.h>
#include "touch_debug.h"
#include "classAD7843.h"
#include "UTFT.h"
#include "config.h"
#include "hal.h"

extern UTFT display;
extern classAD7843 Tactil;

void touch_debug_overlay(void)
{
	/* Leer crudo */
	uint16_t rx = Tactil.TCGetX();
	uint16_t ry = Tactil.TCGetY();
	uint8_t  pen = Tactil.TCIsPenOn();
	uint8_t  v   = Tactil.raw_valid(rx, ry) ? 1 : 0;

	/* Leer ADC raw sin escalar (útil si TCGetX/TCGetY falla) */
	uint16_t rawx = Tactil.ad7843_read(0xD2);
	uint16_t rawy = Tactil.ad7843_read(0x92);

	/* Proyección a pantalla con los defaults de config.h */
	int16_t tx = (int16_t)(((int32_t)(rx - TOUCH_DEF_XMIN) * 239) /
	(TOUCH_DEF_XMAX - TOUCH_DEF_XMIN));
	int16_t ty = (int16_t)(((int32_t)(ry - TOUCH_DEF_YMIN) * 319) /
	(TOUCH_DEF_YMAX - TOUCH_DEF_YMIN));
	if (tx < 0) tx = 0;   if (tx > 239) tx = 239;
	if (ty < 0) ty = 0;   if (ty > 319) ty = 319;

	/* Limpiar zona de debug */
	display.setColor(VGA_BLACK);
	display.fillRect(0, 0, 240, 130);

	display.setColor(VGA_WHITE);
	display.setBackColor(VGA_BLACK);

	/* Línea 1: X / Y escalados (los que usa touch.cpp) */
	display.print("RX:", 10, 10);
	display.printNumI(rx, 50, 10);
	display.print("RY:", 110, 10);
	display.printNumI(ry, 150, 10);

	/* Línea 2: PEN / V (validación) */
	display.print("PEN:", 10, 35);
	display.printNumI(pen, 60, 35);
	display.print("V:", 110, 35);
	display.printNumI(v, 130, 35);

	/* Línea 3: ADC raw (12 bits << 4, valor real del chip) */
	display.print("AX:", 10, 60);
	display.printNumI(rawx >> 4, 50, 60);   /* valor real 0..4095 */
	display.print("AY:", 110, 60);
	display.printNumI(rawy >> 4, 150, 60);

	/* Línea 4: proyección a pantalla */
	display.print("TX:", 10, 85);
	display.printNumI(tx, 50, 85);
	display.print("TY:", 110, 85);
	display.printNumI(ty, 150, 85);

	/* Línea 5: barra de estado visual */
	if (pen) {
		display.setColor(VGA_RED);
		display.fillRect(180, 35, 20, 15);
		} else {
		display.setColor(VGA_DARK_GREEN);
		display.fillRect(180, 35, 20, 15);
	}
}