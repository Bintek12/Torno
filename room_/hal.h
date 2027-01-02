#ifndef HAL_H
#define HAL_H

#include <stdint.h>

void     hal_init(void);
uint32_t millis(void);

uint8_t  hal_read_rain(void);
uint8_t  hal_read_door(void);
uint8_t  hal_read_window(void);
uint8_t  hal_read_presence(void);

uint16_t hal_adc_read(uint8_t channel);
float    hal_adc_to_celsius(uint16_t raw);

void     hal_set_fan(uint8_t on);
void     hal_set_curtains(uint8_t on);
void     hal_set_light(uint8_t on);

void     hal_wdt_init(void);
void     hal_wdt_kick(void);

void     hal_cs_display(uint8_t low);
void     hal_cs_touch(uint8_t low);
void     wdt_early_disable(void);
uint8_t recal_jumper_active(void);

#endif