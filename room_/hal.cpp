#include <avr/io.h>
#include <avr/interrupt.h>
#include "hal.h"
#include "config.h"
#include <util/delay.h>

/* ============================================================
 *  TIMEBASE  (TCD0 @ 1000 Hz → tick de 1 ms)
 * ============================================================ */
static volatile uint32_t g_millis = 0;

static inline void rtc_wait_sync(void) {
	while (RTC.STATUS & RTC_SYNCBUSY_bm) { }
}

ISR(RTC_OVF_vect)
{
    g_millis++;
}

static void timebase_init(void)
{
    
     /*no hay cristal: CLK_RTCSRC_ULP_gc (RC interno, ±10 %). */
	CLK.RTCCTRL = CLK_RTCSRC_ULP_gc | CLK_RTCEN_bm;
   
    /* Esperar a que el oscilador esté listo */
    //while (!(CLK.RTCCTRL & CLK_RTCSRC_gm)) {}  no existe
    _delay_ms(10);   // ULP arranca en < 1 ms

    /* Esperar a que el RTC acepte escritura */
    while (RTC.STATUS & RTC_SYNCBUSY_bm) {}

    /* PER = 327 → 328 cuentas → 99.90 Hz → 10.01 ms por overflow */
    rtc_wait_sync(); RTC.PER      = 327;
    rtc_wait_sync(); RTC.CNT      = 0;
    rtc_wait_sync(); RTC.INTFLAGS = RTC_OVFIF_bm;
    rtc_wait_sync(); RTC.INTCTRL  = RTC_OVFINTLVL_LO_gc;
    rtc_wait_sync(); RTC.CTRL     = RTC_PRESCALER_DIV1_gc;

    PMIC.CTRL |= PMIC_LOLVLEN_bm;
}

uint32_t millis(void) {
	uint32_t m;
	uint8_t sreg = SREG;
	cli();
	m = g_millis * 10UL;
	SREG = sreg;
	return m;
}

/* ============================================================
 *  ADC  (ADCA, 12 bits, single-ended, referencia VCC)
 * ============================================================ */
static void adc_init(void)
{
    PORTA.DIRCLR  = PIN0_bm | PIN1_bm;
    ADCA.CTRLA    = 0;
    ADCA.CTRLB    = ADC_RESOLUTION_12BIT_gc;
    ADCA.REFCTRL  = ADC_REFSEL_INTVCC_gc;
    ADCA.PRESCALER = ADC_PRESCALER_DIV16_gc;   /* 32 MHz / 16 = 2 MHz */
    ADCA.CH0.CTRL = ADC_CH_INPUTMODE_SINGLEENDED_gc;
    ADCA.CTRLA    = ADC_ENABLE_bm;
}

uint16_t hal_adc_read(uint8_t channel)
{
    ADCA.CH0.MUXCTRL = (uint8_t)(channel << ADC_CH_MUXPOS_gp);
    ADCA.CH0.CTRL   |= ADC_CH_START_bm;
    while (!(ADCA.CH0.INTFLAGS & ADC_CH_CHIF_bm)) {}
    ADCA.CH0.INTFLAGS = ADC_CH_CHIF_bm;
    return ADCA.CH0.RES;
}

float hal_adc_to_celsius(uint16_t raw)
{
    /* Sensor tipo LM35: 10 mV/°C, salida single-ended. */
    float mv = (float)raw * (float)ADC_VREF_MV / (float)ADC_MAX;
    return mv / 10.0f;
}

/* ============================================================
 *  ENTRADAS DIGITALES
 * ============================================================ */
static void digital_input_init(PORT_t *port, uint8_t pin_bm)
{
    port->DIRCLR = pin_bm;
    /* pull-up interno por pin */
    if      (pin_bm == PIN0_bm) port->PIN0CTRL = PORT_OPC_PULLUP_gc;
    else if (pin_bm == PIN1_bm) port->PIN1CTRL = PORT_OPC_PULLUP_gc;
    else if (pin_bm == PIN2_bm) port->PIN2CTRL = PORT_OPC_PULLUP_gc;
    else if (pin_bm == PIN3_bm) port->PIN3CTRL = PORT_OPC_PULLUP_gc;
    else if (pin_bm == PIN4_bm) port->PIN4CTRL = PORT_OPC_PULLUP_gc;
    else if (pin_bm == PIN5_bm) port->PIN5CTRL = PORT_OPC_PULLUP_gc;
    else if (pin_bm == PIN6_bm) port->PIN6CTRL = PORT_OPC_PULLUP_gc;
    else if (pin_bm == PIN7_bm) port->PIN7CTRL = PORT_OPC_PULLUP_gc;
}

static uint8_t read_digital(PORT_t *port, uint8_t pin_bm, uint8_t active_low)
{
    uint8_t raw = (port->IN & pin_bm) ? 1 : 0;
    return active_low ? (uint8_t)!raw : raw;
}

uint8_t hal_read_rain(void)     { return read_digital(&RAIN_PORT,     RAIN_PIN_bm,     RAIN_ACTIVE_LOW);     }
uint8_t hal_read_door(void)     { return read_digital(&DOOR_PORT,     DOOR_PIN_bm,     DOOR_ACTIVE_LOW);     }
uint8_t hal_read_window(void)   { return read_digital(&WINDOW_PORT,   WINDOW_PIN_bm,   WINDOW_ACTIVE_LOW);   }
uint8_t hal_read_presence(void) { return read_digital(&PRESENCE_PORT, PRESENCE_PIN_bm, PRESENCE_ACTIVE_LOW); }

/* ============================================================
 *  SALIDAS (actuadores)
 * ============================================================ */
static void digital_output_init(PORT_t *port, uint8_t pin_bm, uint8_t active_low)
{
    port->DIRSET = pin_bm;
    /* Estado seguro al arrancar: apagado */
    if (active_low) port->OUTSET = pin_bm;   /* nivel alto = OFF */
    else            port->OUTCLR = pin_bm;   /* nivel bajo = OFF */
}

static void write_digital(PORT_t *port, uint8_t pin_bm, uint8_t on, uint8_t active_low)
{
    uint8_t level = active_low ? (uint8_t)!on : on;
    if (level) port->OUTSET = pin_bm;
    else       port->OUTCLR = pin_bm;
}
//	Actuador con boton para apagar y encender Ventilador
void hal_set_fan(uint8_t on)      { write_digital(&FAN_PORT,     FAN_PIN_bm,     on, FAN_ACTIVE_LOW);     }  
//	Actuador con boton para correr cortinas
void hal_set_curtains(uint8_t on) { write_digital(&CURTAIN_PORT, CURTAIN_PIN_bm, on, CURTAIN_ACTIVE_LOW); }
//	Actuador con boton para Apagar y encender la Luz	
void hal_set_light(uint8_t on)    { write_digital(&LIGHT_PORT,   LIGHT_PIN_bm,   on, LIGHT_ACTIVE_LOW);   }

/* ============================================================
 *  WATCHDOG
 * ============================================================ */
void hal_wdt_init(void)
{
    CCP = CCP_IOREG_gc;
    WDT.CTRL = WDT_CTRL_VALUE;
}

void hal_wdt_kick(void)
{
	__asm__ __volatile__("wdr");
}

void wdt_early_disable(void) {
	CCP = CCP_IOREG_gc;
	WDT.CTRL = (WDT.CTRL & ~WDT_ENABLE_bm) | WDT_CEN_bm; // Deshabilita el WDT
}
/* ============================================================
 *  CS de periféricos SPI
 * ============================================================ */
/*
void hal_cs_display(uint8_t low)
{
    if (low) CS_DISPLAY_PORT.OUTCLR = CS_DISPLAY_bm;
    else     CS_DISPLAY_PORT.OUTSET = CS_DISPLAY_bm;
}

void hal_cs_touch(uint8_t low)
{
    if (low) CS_TOUCH_PORT.OUTCLR = CS_TOUCH_bm;
    else     CS_TOUCH_PORT.OUTSET = CS_TOUCH_bm;
}
*/
/* llave de recalibracion en el pin */
uint8_t recal_jumper_active(void)
{
	RECAL_PORT.DIRCLR = RECAL_PIN_bm;
	if (RECAL_PIN_bm == PIN6_bm) RECAL_PORT.PIN6CTRL = PORT_OPC_PULLUP_gc;
	_delay_ms(5);
	return (RECAL_PORT.IN & RECAL_PIN_bm) ? 0 : 1;
}


/* ============================================================
 *  HAL INIT
 * ============================================================ */
void hal_init(void)
{
    /* 1. Entradas digitales con pull-up */
    digital_input_init(&RAIN_PORT,     RAIN_PIN_bm);
    digital_input_init(&DOOR_PORT,     DOOR_PIN_bm);
    digital_input_init(&WINDOW_PORT,   WINDOW_PIN_bm);
    digital_input_init(&PRESENCE_PORT, PRESENCE_PIN_bm);

    /* 2. Salidas en estado seguro (OFF) */
    digital_output_init(&FAN_PORT,     FAN_PIN_bm,     FAN_ACTIVE_LOW);
    digital_output_init(&CURTAIN_PORT, CURTAIN_PIN_bm, CURTAIN_ACTIVE_LOW);
    digital_output_init(&LIGHT_PORT,   LIGHT_PIN_bm,   LIGHT_ACTIVE_LOW);

    /* 3. Pines SPI: SCK y MOSI salidas, MISO entrada */
	/*
    SPI_PORT.DIRSET = SPI_SCK_bm | SPI_MOSI_bm;
    SPI_PORT.DIRCLR = SPI_MISO_bm;
    CS_DISPLAY_PORT.DIRSET = CS_DISPLAY_bm;
    CS_DISPLAY_PORT.OUTSET = CS_DISPLAY_bm;   
    CS_TOUCH_PORT.DIRSET   = CS_TOUCH_bm;
    CS_TOUCH_PORT.OUTSET   = CS_TOUCH_bm;
*/
    /* 4. Timebase y ADC */
    timebase_init();
    adc_init();

    /* 5. Watchdog (última, cuando todo está estable) */
    //hal_wdt_init();
}