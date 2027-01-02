#include "touch.h"
#include "screens.h"
#include "state.h"
#include "hal.h"
#include "classAD7843.h"
#include <avr/eeprom.h>
#include "config.h"
#include "UTFT.h"
#include <util/delay.h>

/* ===== Calibración activa (RAM) ===== */
uint16_t g_xmin = TOUCH_DEF_XMIN;
uint16_t g_xmax = TOUCH_DEF_XMAX;
uint16_t g_ymin = TOUCH_DEF_YMIN;
uint16_t g_ymax = TOUCH_DEF_YMAX;

/* ===== Estado del scan ===== */
static uint8_t last_pressed = 0;
static int16_t last_tx = 0, last_ty = 0;

/* ===== Carga desde EEPROM ===== */
uint8_t touch_cal_load(void)
{
    if (eeprom_read_word((uint16_t *)EE_MAGIC) != EE_MAGIC_VAL) {
        return 0;            /* EEPROM virgen ? usar defaults de config.h */
    }
    g_xmin = eeprom_read_word((uint16_t *)EE_X_MIN);
    g_xmax = eeprom_read_word((uint16_t *)EE_X_MAX);
    g_ymin = eeprom_read_word((uint16_t *)EE_Y_MIN);
    g_ymax = eeprom_read_word((uint16_t *)EE_Y_MAX);
    return 1;
}

/* ===== Scan periódico (llamado desde el scheduler) ===== */
void touch_scan(void)
{
    uint16_t rx = Tactil.TCGetX();
    uint16_t ry = Tactil.TCGetY();
    uint8_t pressed = Tactil.raw_valid(rx, ry) ? 1 : 0;

    /* Guard por si la calibración quedó a 0 */
    uint16_t dx = (g_xmax > g_xmin) ? (g_xmax - g_xmin) : 1;
    uint16_t dy = (g_ymax > g_ymin) ? (g_ymax - g_ymin) : 1;

    if (pressed && !last_pressed) {
        /* Flanco de bajada (PRESS) */
        int16_t tx = (int16_t)(((int32_t)(rx - g_xmin) * 239) / dx);
        int16_t ty = (int16_t)(((int32_t)(ry - g_ymin) * 319) / dy);
        if (tx < 0)   tx = 0;   if (tx > 239) tx = 239;
        if (ty < 0)   ty = 0;   if (ty > 319) ty = 319;

        last_tx = tx; last_ty = ty;
        g_state.last_touch_ms = millis();

        if (g_screen && g_screen->on_touch) {
            g_screen->on_touch(tx, ty, TOUCH_PRESS);
        }
    }
    else if (!pressed && last_pressed) {
        /* Flanco de subida (RELEASE) — usar coordenadas del último PRESS */
        if (g_screen && g_screen->on_touch) {
            g_screen->on_touch(last_tx, last_ty, TOUCH_RELEASE);
        }
    }
    last_pressed = pressed;
}

static uint16_t median_u16(uint16_t *a, uint8_t n) {
	for (uint8_t i = 1; i < n; i++) {
		uint16_t key = a[i];
		int8_t j = i - 1;
		while (j >= 0 && a[j] > key) {
			a[j + 1] = a[j];
			j--;
		}
		a[j + 1] = key;
	}
	return a[n / 2];
}

/* ===== Calibración de 4 puntos ===== */
void touch_calibrate(void)
{
    /* Solo 3 puntos: TL, TR, BL. BR se omite porque su lectura
     * queda muy cerca del estado "idle" del panel (252, 318). */
    static const uint16_t cx[3] = { 20, 220,  20 };
    static const uint16_t cy[3] = { 20,  20, 300 };
    uint16_t rawX[3], rawY[3];

    display.clrScr();
    display.setFont(font8x12);
    display.setColor(VGA_YELLOW);
    display.setBackColor(VGA_BLACK);
    display.print("CAL TOUCH",       30, 130);
    display.print("Toca los 3 puntos", 30, 160);

    for (uint8_t i = 0; i < 3; i++) {
        display.setColor(0xF800);
        display.fillCircle(cx[i], cy[i], 10);

        /* Esperar toque válido con timeout de 15 s */
        uint32_t t0 = millis();
        uint16_t rx, ry;
        for (;;) {
            rx = Tactil.TCGetX();
            ry = Tactil.TCGetY();
            if (Tactil.raw_valid(rx, ry)) break;

            hal_wdt_kick();
            if ((millis() - t0) > 15000UL) {
                display.setColor(VGA_WHITE);
                display.setBackColor(VGA_BLACK);
                display.print("TIMEOUT", 30, 220);
                while (1) { hal_wdt_kick(); _delay_ms(100); }
            }
            _delay_ms(10);
        }

        /* Promediar 8 muestras (mediana) */
        uint16_t xs[8], ys[8];
        uint8_t n = 0;
        for (uint8_t k = 0; k < 8 && n < 8; k++) {
            if (Tactil.raw_valid(Tactil.TCGetX(), Tactil.TCGetY())) {
                xs[n] = Tactil.TCGetX();
                ys[n] = Tactil.TCGetY();
                n++;
            }
            hal_wdt_kick();
            _delay_ms(20);
        }
        if (n < 4) { i--; continue; }

        /* Ordenar y tomar mediana (descarta outliers) */
        for (uint8_t a = 1; a < n; a++) {
            uint16_t key = xs[a];
            int8_t j = a - 1;
            while (j >= 0 && xs[j] > key) { xs[j+1] = xs[j]; j--; }
            xs[j+1] = key;
        }
        for (uint8_t a = 1; a < n; a++) {
            uint16_t key = ys[a];
            int8_t j = a - 1;
            while (j >= 0 && ys[j] > key) { ys[j+1] = ys[j]; j--; }
            ys[j+1] = key;
        }
        rawX[i] = xs[n/2];
        rawY[i] = ys[n/2];

        /* Esperar release: raw_valid vuelve a 0 (idle) */
        uint32_t t_rel = millis();
        while (Tactil.raw_valid(Tactil.TCGetX(), Tactil.TCGetY())) {
            hal_wdt_kick();
            _delay_ms(5);
            if ((millis() - t_rel) > 3000UL) break;
        }

        display.setColor(VGA_BLACK);
        display.fillRect(cx[i] - 12, cy[i] - 12, 24, 24);
        _delay_ms(150);
    }

    /* Calcular min/max: 3 puntos (TL, TR, BL) */
    uint16_t xmin, xmax, ymin, ymax;
    if (rawX[0] < rawX[1]) { xmin = rawX[0]; xmax = rawX[1]; }
    else                   { xmin = rawX[1]; xmax = rawX[0]; }

    if (rawY[0] < rawY[2]) { ymin = rawY[0]; ymax = rawY[2]; }
    else                   { ymin = rawY[2]; ymax = rawY[0]; }

    /* Validación: rango real esperado 231 (X) y 279 (Y) */
    if ((xmax - xmin) < 150 || (ymax - ymin) < 150) {
        display.setColor(VGA_WHITE);
        display.setBackColor(VGA_BLACK);
        display.print("CAL MALA", 30, 220);
        while (1) { hal_wdt_kick(); _delay_ms(100); }
    }

    eeprom_update_word((uint16_t *)EE_X_MIN, xmin);
    eeprom_update_word((uint16_t *)EE_X_MAX, xmax);
    eeprom_update_word((uint16_t *)EE_Y_MIN, ymin);
    eeprom_update_word((uint16_t *)EE_Y_MAX, ymax);
    eeprom_update_word((uint16_t *)EE_MAGIC, EE_MAGIC_VAL);

    g_xmin = xmin; g_xmax = xmax;
    g_ymin = ymin; g_ymax = ymax;

    display.setColor(VGA_WHITE);
    display.setBackColor(VGA_BLACK);
    display.print("OK", 100, 220);
    _delay_ms(800);
}