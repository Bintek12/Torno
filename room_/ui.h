#ifndef UI_H
#define UI_H

#include <stdint.h>
#include "state.h"

/* ============================================================
 *  Paleta RGB565 (debe coincidir con el bitmap de fondo)
 * ============================================================ */
#define UI_COLOR_BG             0x1082   /* fondo interior de recuadros */
#define UI_COLOR_LABEL          0x7BEF   /* etiquetas grises (INTERIOR, RAIN...) */
#define UI_COLOR_VALUE_CYAN     0x065F   /* valores temperatura */
#define UI_COLOR_VALUE_AMB      0xFC60   /* DOOR */
#define UI_COLOR_VALUE_GRN      0x07E6   /* WINDOW / ON */
#define UI_COLOR_VALUE_RED      0xF9A8   /* PRESENCE */
#define UI_COLOR_PILL_BG        0x0841   /* fondo de los pills ON/OFF */
#define UI_COLOR_BADGE_BG       0x065F   /* fondo del badge AUTO/MANUAL */
#define UI_COLOR_BADGE_TXT      0x0A0E   /* texto del badge (oscuro) */

/* Colores por actuador (para el texto ON/OFF) */
#define UI_COLOR_FAN_ON         0x07E6
#define UI_COLOR_FAN_OFF        0x065F
#define UI_COLOR_CURTAIN_ON     0x07E6
#define UI_COLOR_CURTAIN_OFF    0x9A5F   /* púrpura */
#define UI_COLOR_LIGHT_ON       0x07E6
#define UI_COLOR_LIGHT_OFF      0xFEA0   /* amarillo */

/* Texto placeholder mientras no hay medición válida */
#define UI_PLACEHOLDER_TEMP     "--.-"
#define UI_PLACEHOLDER_STATE    "--"
#define UI_PLACEHOLDER_ONOFF    "OFF"

/* ============================================================
 *  API principal de la UI
 * ============================================================ */

/* Pinta los placeholders (--.-, --, OFF, AUTO) sobre el bitmap ya cargado.
 * Llamar UNA vez tras display_draw_background(). */
void ui_initial_paint(void);

/* Consume g_state.ui_dirty y redibuja SOLO los widgets marcados.
 * Llamar periódicamente desde la tarea de UI del scheduler.
 * Internamente ignora la llamada si la pantalla activa no es screen_main. */
void ui_process_dirty(void);

/* ============================================================
 *  Widgets individuales (opcionales, para refresco forzado)
 * ============================================================
 * Útiles si en algún momento quieres forzar el repintado inmediato
 * de un widget desde un handler táctil (en lugar de esperar a que
 * la tarea ui_process_dirty lo haga en su próximo tick de 50 ms).
 * Si no los necesitas desde fuera, puedes hacerlos static en ui.c
 * y eliminar estos prototipos. */
void ui_draw_temp_int(void);
void ui_draw_temp_ext(void);
void ui_draw_rain(void);
void ui_draw_door(void);
void ui_draw_window(void);
void ui_draw_presence(void);
void ui_draw_fan(void);
void ui_draw_curtains(void);
void ui_draw_light(void);
void ui_draw_mode(void);

/* ============================================================
 *  Pantalla de configuración (si la implementas)
 * ============================================================ */
//void ui_draw_config_menu(void);   /* opcional */

#endif