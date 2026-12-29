#include <avr/eeprom.h>
#include "xmega_eeprom.h"

void cal_save(uint16_t xmin, uint16_t xmax,
              uint16_t ymin, uint16_t ymax)
{
    eeprom_update_word((uint16_t *)EE_X_MIN, xmin);
    eeprom_update_word((uint16_t *)EE_X_MAX, xmax);
    eeprom_update_word((uint16_t *)EE_Y_MIN, ymin);
    eeprom_update_word((uint16_t *)EE_Y_MAX, ymax);
    eeprom_update_word((uint16_t *)EE_MAGIC, EE_MAGIC_VAL);
}

uint8_t cal_load(uint16_t *xmin, uint16_t *xmax,
                 uint16_t *ymin, uint16_t *ymax)
{
    if (eeprom_read_word((uint16_t *)EE_MAGIC) != EE_MAGIC_VAL) return 0;
    *xmin = eeprom_read_word((uint16_t *)EE_X_MIN);
    *xmax = eeprom_read_word((uint16_t *)EE_X_MAX);
    *ymin = eeprom_read_word((uint16_t *)EE_Y_MIN);
    *ymax = eeprom_read_word((uint16_t *)EE_Y_MAX);
    return 1;
}