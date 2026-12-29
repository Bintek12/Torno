#ifndef SCREENS_H
#define SCREENS_H

#include <stdint.h>

/* Tipos de evento tactil */
#define TOUCH_PRESS     1
#define TOUCH_RELEASE   2
#define TOUCH_HOLD      3

typedef struct screen_s {
	const char *name;
	void (*enter)(void);
	void (*tick)(void);
	void (*on_touch)(int16_t x, int16_t y, uint8_t kind);
	void (*exit)(void);
} screen_t;

/* Puntero a la pantalla activa. NULL antes de screen_switch(). */
extern const screen_t *g_screen;

/* Pantallas disponibles */
extern const screen_t screen_main;
extern const screen_t screen_config;

/* Cambia de pantalla: exit() de la actual ? set ? enter() de la nueva */
void screen_switch(const screen_t *next);

#endif