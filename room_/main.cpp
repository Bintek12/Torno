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

classAD7843 Tactil;
classW25Qflash wflash;
classSPI SPIc(&SPIC);
UTFT display;
classClock clock;
classUsart Serial(&USARTE0);

void ui_initial_paint(void);
//uint8_t touch_cal_load(void);

void app_init(void)
{
	/* 1. Reloj */
	clock.system_clocks_init();

	/* 2. UART de debug */
	Serial.usart0_init();

	/* 3. HAL: pines, ADC, WDT, timebase */
	hal_init();

	/* 4. Display: SPI + inicialización del ILI9341 */
	display.disp_x_size = 240;
	display.disp_y_size = 320;
	display.InitLCD(PORTRAIT);
	display.clrScr();
	display.drawBitmap(0,160,240,150,1032192,1); // Imagen de fondo.raw

	/* 5. Táctil: lectura de calibración (EEPROM o defaults) */
    if (!touch_cal_load()) {
	    /* Primer arranque: calibrar antes de entrar al superloop */
	    touch_calibrate();
    }
    else {
	    /* Opcional: jumper de recalibración forzada */
	    if (recal_jumper_active()) {
		    touch_calibrate();
	    }
	}	
	/* 6. Estado global */
	state_init();

	/* 7. Scheduler */
	scheduler_init();

	/* 8. Pantalla inicial: enter() pinta el bitmap + placeholders */
	screen_switch(&screen_main);
}

void app_run(void){
	for (;;) {
		scheduler_tick(millis());
	}
}

int main(void){
	app_init();
	sei();          /* interrupciones activas para timebase y UART */
	app_run();
	return 0;
}


