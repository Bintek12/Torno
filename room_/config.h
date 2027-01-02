#ifndef CONFIG_H
#define CONFIG_H

#include <avr/io.h>

/* ============ RELOJ ============ */
//#define F_CPU                   32000000UL

/* ============ PERIODOS DEL SCHEDULER ============ */
#define PERIOD_TOUCH_MS         20
#define PERIOD_UI_MS            50
#define PERIOD_SENS_DIG_MS      200
#define PERIOD_SENS_ANA_MS      1000
#define PERIOD_CONTROL_MS       500
#define PERIOD_HEARTBEAT_MS     1000

/* ============ ADC / TEMPERATURA ============ */
#define TEMP_INT_CH             0        /* PA0 = ADC0 */
#define TEMP_EXT_CH             1        /* PA1 = ADC1 */
#define ADC_VREF_MV   2062   // VCC/1.6 con VCC=3300 mV

//#define ADC_VREF_MV             3300     /* VCC como referencia */
#define ADC_MAX                 4095

/* ============ ENTRADAS DIGITALES (sensores) ============ */
#define RAIN_PORT               PORTD
#define RAIN_PIN_bm             PIN0_bm
#define DOOR_PORT               PORTD
#define DOOR_PIN_bm             PIN1_bm
#define WINDOW_PORT             PORTA
#define WINDOW_PIN_bm           PIN4_bm
#define PRESENCE_PORT           PORTA
#define PRESENCE_PIN_bm         PIN5_bm

/* Polaridad: 1 = cierra a GND cuando está activo */
#define RAIN_ACTIVE_LOW         1
#define DOOR_ACTIVE_LOW         1
#define WINDOW_ACTIVE_LOW       1
#define PRESENCE_ACTIVE_LOW     1

/* ============ SALIDAS (actuadores) ============ revisado ok*/  
#define FAN_PORT                PORTB
#define FAN_PIN_bm              PIN0_bm
#define CURTAIN_PORT            PORTB
#define CURTAIN_PIN_bm          PIN3_bm
#define LIGHT_PORT              PORTB
#define LIGHT_PIN_bm            PIN1_bm

/* Polaridad relé: 1 = activa con nivel bajo (módulos típicos) revisado ok*/
#define FAN_ACTIVE_LOW          0
#define CURTAIN_ACTIVE_LOW      0
#define LIGHT_ACTIVE_LOW        0

/* ============ SPI / DISPLAY / TOUCH ============ */
/*
#define SPI_PORT                PORTC
#define SPI_SCK_bm              PIN7_bm
#define SPI_MISO_bm             PIN6_bm
#define SPI_MOSI_bm             PIN5_bm
#define CS_DISPLAY_PORT         PORTC
#define CS_DISPLAY_bm           PIN4_bm
#define CS_TOUCH_PORT           PORTC
#define CS_TOUCH_bm             PIN3_bm
*/
/* ============ UART DEBUG ============ */
#define UART_BAUD               115200
#define UART_BSEL               ((F_CPU / (16UL * UART_BAUD)) - 1)

/* ============ UMBRALES DE CONTROL AUTO ============ */
#define TEMP_FAN_ON             28.0f
#define TEMP_FAN_OFF            26.0f
#define LUZ_TIMEOUT_MS          60000UL

/* ============ EEPROM ============ */
#define EE_X_MIN                0
#define EE_X_MAX                2
#define EE_Y_MIN                4
#define EE_Y_MAX                6
#define EE_MAGIC                8
#define EE_MAGIC_VAL            0xC0DEu

#define TOUCH_DEF_XMIN          200
#define TOUCH_DEF_XMAX          3800
#define TOUCH_DEF_YMIN          250
#define TOUCH_DEF_YMAX          3750

#define PERIOD_SCREEN_TICK_MS   50

/* ============ WATCHDOG ============ */
/* PER=0x0C → 4K ciclos del reloj WDT (1 kHz) ≈ 4 s */
//#define WDT_CTRL_VALUE  ((0x0Cu << WDT_PER_gp) | WDT_ENABLE_bm | WDT_CEN_bm)
// En config.h
#define WDT_CTRL_VALUE (WDT_ENABLE_bm | WDT_PER_2KCLK_gc | WDT_CEN_bm)
//#define WDT_CTRL_VALUE (WDT_ENABLE_bm | WDT_PER_2048CLK_gc | WDT_CEN_bm)

/* jumper a GND = recalibrar al arrancar */
#define RECAL_PORT      PORTA
#define RECAL_PIN_bm    PIN7_bm   

#endif