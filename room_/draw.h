#ifndef DRAW_H
#define DRAW_H

#include <stdint.h>

void draw_init(void);
void draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void draw_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void draw_text(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg);
void draw_cross(uint16_t cx, uint16_t cy, uint16_t color);

#endif