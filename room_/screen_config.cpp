#include "screens.h"
#include "state.h"
//#include "display.h"
#include "ui.h"

static void cfg_enter(void)
{
	//display.clrScr();//display_clear();
	// Imagen de fondo para pantalla de configuracion.raw
	//display.drawBitmap(0,160,240,150,1032192,1);  //ui_draw_config_menu();
	
	 // Imagen de fondo.raw

}

static void cfg_tick(void)
{
	/* Sólo si hay contenido animado (gráfico de temperatura, reloj, etc.) */
}

static void cfg_on_touch(int16_t x, int16_t y, uint8_t kind)
{
	if (kind != TOUCH_PRESS) return;

	/* Botón "Atrás" en esquina inferior izquierda */
	if (x >= 10 && x <= 70 && y >= 290 && y <= 315) {
		screen_switch(&screen_main);
		return;
	}
	/* Otros controles del menú de configuración... */
}

static void cfg_exit(void)
{
	/* Nada especial */
}

const screen_t screen_config = {
	.name     = "config",
	.enter    = cfg_enter,
	.tick     = cfg_tick,
	.on_touch = cfg_on_touch,
	.exit     = cfg_exit,
};