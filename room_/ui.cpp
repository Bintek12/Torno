/*
Cada ui_draw_*() usa las coordenadas que te pasé antes (interior en (42,66), exterior en (159,66), etc.) 
y pinta con tu UTFT-like.
*/
#include <avr/io.h>
#include "ui.h"
#include "screens.h"

void ui_initial_paint(void);   /* pinta placeholders encima del bitmap */
void ui_process_dirty(void);   /* consume g_state.ui_dirty y redibuja solo lo sucio */

void ui_draw_temp_int(){
	
}
void ui_draw_temp_ext(){
	
}
void ui_draw_rain(){
	
}
void ui_draw_door(){
	
}
void ui_draw_window(){
	
}
void ui_draw_presence(){
	
}
void ui_draw_fan(){
	
}
void ui_draw_curtains(){
	
}
void ui_draw_light(){
	
}
void ui_draw_mode(){
	
}

void ui_process_dirty(void){
	if (g_screen != &screen_main) return;   /* solo pintar si estamos en main */
	uint16_t d = g_state.ui_dirty;
	if (!d) return;
	if (d & DIRTY_TEMP_INT)  ui_draw_temp_int();//espera el valor en g_state.temp_int_x10
	if (d & DIRTY_TEMP_EXT)  ui_draw_temp_ext();
	if (d & DIRTY_RAIN)      ui_draw_rain();
	if (d & DIRTY_DOOR)      ui_draw_door();
	if (d & DIRTY_WINDOW)    ui_draw_window();
	if (d & DIRTY_PRESENCE)  ui_draw_presence();
	if (d & DIRTY_FAN)       ui_draw_fan();
	if (d & DIRTY_CURTAIN)   ui_draw_curtains();
	if (d & DIRTY_LIGHT)     ui_draw_light();
	if (d & DIRTY_MODE)      ui_draw_mode();
	g_state.ui_dirty = 0;
}

void ui_initial_paint(void){
	ui_draw_temp_int();    /* pinta "--.-" o el valor si ya hay */
	ui_draw_temp_ext();
	ui_draw_rain();
	ui_draw_door();
	ui_draw_window();
	ui_draw_presence();
	ui_draw_fan();
	ui_draw_curtains();
	ui_draw_light();
	ui_draw_mode();
}


static const struct { uint16_t x, y, w, h; } rect_temp_int = { 36, 63, 52, 22 };
static const struct { uint16_t x, y, w, h; } rect_temp_ext = {153, 63, 52, 22 };
static const struct { uint16_t x, y, w, h; } rect_rain     = { 38,122, 70, 14 };
/* ... etc ... */
static const struct { uint16_t x, y, w, h; } pill_fan = {166,196,58,18};
static const struct { uint16_t x, y, w, h; } pill_cur = {166,240,58,18};
static const struct { uint16_t x, y, w, h; } pill_lgt = {166,284,58,18};
	