/*
 * Room.c
 *
 * Created: 28/12/2026 10:42:31
 * Author : Nhala
 */ 

#include <avr/io.h>
#include <avr/interrupt.h>
#include "config.h"
#include "hal.h"
#include "state.h"
#include "touch.h"
#include "scheduler.h"
#include "screens.h"
#include "classAD7843.h"
#include "classW25Qflash.h"
#include "classSPI.h"
#include "classClock.h"
#include "classUsart.h"
#include "UTFT.h"
#include <stdio.h>
#include "classSSD1306.h"


classSSD1306 Oled96;
classAD7843 Tactil;
classW25Qflash wflash;
classSPI SPIc(&SPIC);
UTFT display;
classClock Reloj;
classUsart Serial(&USARTE0);

void ui_initial_paint(void);
//uint8_t touch_cal_load(void);

void twie_init(void)
{
	// 1) Workaround errata XMEGA: forzar SDA/SCL a 0 antes de habilitar el TWI
	PORTE.OUT    &= ~(PIN0_bm | PIN1_bm);
	PORTE.DIRCLR  =  (PIN0_bm | PIN1_bm);          // Configurar como entradas

	// 2) Configurar los pines para modo I2C con pull-up interno
	PORTE.PIN0CTRL = PORT_OPC_WIREDANDPULL_gc;     // SCL
	PORTE.PIN1CTRL = PORT_OPC_WIREDANDPULL_gc;     // SDA

	// 3) Habilitar el periférico TWI (módulo)
	//    Usamos el nombre TWI_ENABLE_bm. Si tu header no lo tiene,
	//    puedes usar directamente (1 << 0) o 0x01.
	TWIE.CTRL =  0x01; //TWI_ENABLE_bm;                     // Equivale a 0x01

	// 4) Habilitar el modo Maestro (Master)
	//    El nombre correcto en XMEGA es TWI_MASTER_ENABLE_bm (0x08).
	TWIE.MASTER.CTRLA = TWI_MASTER_ENABLE_bm;      // Equivale a 0x08

	// 5) Configurar la velocidad del bus (Baudrate) para 100 kHz
	//    Asumiendo que CLK.PER = 32 MHz:
	//    BAUD = fPER / (2 * fSCL) - 5 = 32.000.000 / (2 * 100.000) - 5 = 155
	TWIE.MASTER.BAUD = 155;                        // Ajusta si tu CLK.PER es distinto
}

void clock_init_32MHz(void) {
	// 1. Habilitar los osciladores internos necesarios.
	//    Se deben habilitar los tres: RC32M (32MHz), RC2M (2MHz) y RC32K (32.768kHz).
	//    La habilitación del RC2M es un requisito errata conocido en algunos XMEGA
	//    para que el DFLL del RC32M funcione correctamente.
	OSC.CTRL |= OSC_RC32MEN_bm | OSC_RC2MEN_bm | OSC_RC32KEN_bm;

	// 2. Esperar a que los osciladores estén estables.
	while ((OSC.STATUS & OSC_RC32MRDY_bm) == 0) { /* esperar RC32M */ }
	while ((OSC.STATUS & OSC_RC2MRDY_bm) == 0) { /* esperar RC2M  */ }
	while ((OSC.STATUS & OSC_RC32KRDY_bm) == 0) { /* esperar RC32K */ }

	// 3. Habilitar el DFLL en ambos osciladores (RC32M y RC2M).
	//    El DFLL usa el oscilador interno de 32.768 kHz como referencia
	//    para autocalibrar la frecuencia, compensando derivas por temperatura.
	DFLLRC32M.CTRL = DFLL_ENABLE_bm;
	DFLLRC2M.CTRL  = DFLL_ENABLE_bm;

	// 4. Seleccionar el oscilador RC de 32 MHz como fuente del reloj del sistema.
	//    La escritura en el registro CLK.CTRL requiere una secuencia de protección (CCP).
	CCP = CCP_IOREG_gc;                  // Habilitar escritura protegida
	CLK.CTRL = CLK_SCLKSEL_RC32M_gc;     // El sistema ahora corre a 32 MHz
}

void app_init(void)
{
	 /* 1. Reloj */
	// Reloj.system_clocks_init();
	 clock_init_32MHz();
	 /* 1. Inicializacion del SPI OLED 0,9'' */
	 twie_init();
	 Oled96.OledInit();
	 Oled96.clear();
	 Oled96.show();
	 Oled96.terminalClear();
	 Oled96.drawString("Oled .96 Displ",10,5);
	 Oled96.drawString("iniciado ",10,20);
	 Oled96.drawString("correctamente",10,35);
	 // Ejemplo dinámico
	 char buf[64];
	 snprintf(buf, sizeof(buf),	 "Uptime: %lu s, RAM libre: %u bytes",	 (unsigned long)(millis()/1000), 1000u);
	 Oled96.terminalPrintln(buf);
	// Oled96.show();
	 
	 	 
	 
	 
	

	/* 2. UART de debug */
	//Serial.usart0_init();
	//Serial.uart_puts("Puerto serial iniciado");

	/* 3. HAL: pines, ADC, WDT, timebase */
	//hal_init();
	//Serial.uart_puts("Puertos y configuracion cargada");

	/* 4. Display: SPI + inicialización del ILI9341 */
	//display.disp_x_size = 240;
	//display.disp_y_size = 320;
	//display.InitLCD(PORTRAIT);
	//display.clrScr();
	//display.drawBitmap(0,160,240,150,1032192,1); // Imagen de fondo.raw
	//Serial.uart_puts("DisplY  TFT configurado");
	
	


	/* 5. Táctil: lectura de calibración (EEPROM o defaults) */
   // if (!touch_cal_load()) {
	    /* Primer arranque: calibrar antes de entrar al superloop */
	//    touch_calibrate();
   // }
   // else {
	    /* Opcional: jumper de recalibración forzada */
	//    if (recal_jumper_active()) {
	//	    touch_calibrate();
	//    }
	//}	
	/* 6. Estado global */
	//state_init();

	/* 7. Scheduler */
	//scheduler_init();

	/* 8. Pantalla inicial: enter() pinta el bitmap + placeholders */
	//screen_switch(&screen_main);
	
}

void app_run(void){
	for (;;) {
		scheduler_tick(millis());
	}
}

int main(void){
	app_init();
	sei();          /* interrupciones activas para timebase y UART */
	//app_run();
	return 0;
}


