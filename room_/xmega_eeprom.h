#ifndef XMEGA_EEPROM_H
#define XMEGA_EEPROM_H

#include <stdint.h>

/* Mapa de la EEPROM interna del ATxmega32A4U (2 KB).
 * Direcciones en bytes. */
#define EE_X_MIN   0
#define EE_X_MAX   2
#define EE_Y_MIN   4
#define EE_Y_MAX   6
#define EE_MAGIC   8

#define EE_MAGIC_VAL 0xC0DEu

/* Guarda las 4 constantes y el magic. */
void cal_save(uint16_t xmin, uint16_t xmax,
              uint16_t ymin, uint16_t ymax);

/* Devuelve 1 si el magic es correcto y rellena las 4 constantes.
 * Devuelve 0 si la EEPROM está virgen o corrupta. */
uint8_t cal_load(uint16_t *xmin, uint16_t *xmax,
                 uint16_t *ymin, uint16_t *ymax);

#endif