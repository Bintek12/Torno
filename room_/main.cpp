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

#include "touch_debug.h"

classSSD1306 Oled96;
classAD7843 Tactil;
classW25Qflash wflash;
classSPI SPIc(&SPIC);
UTFT display;
classClock Reloj;
classUsart Serial(&USARTE0);

void ui_initial_paint(void);
//uint8_t touch_cal_load(void);

void app_init(void)
{
	 /* 1. Reloj */
	 Reloj.system_clocks_init();
	 sei(); 
	 /* 1. Inicializacion del SPI OLED 0,9'' */
	 Tactil.TCInit();
	 Oled96.OledInit();
	 Oled96.clear();
	 Oled96.show();
	 _delay_ms(500);
	
	 Oled96.drawString("Terminal",1,5);
	 Oled96.drawString("AUTO",1,96);
	 Oled96.show();
	 char buf[64];
	 snprintf(buf, sizeof(buf),"Reloj de arranque OK");
	 Oled96.terminalPrintln(buf);
	 snprintf(buf, sizeof(buf),"OLED iniciado OK");
	 Oled96.terminalPrintln(buf);
	
	/* 2. UART de debug */
	Serial.usart0_init();
	snprintf(buf, sizeof(buf),"Serial iniciado OK");
	Oled96.terminalPrintln(buf);

	/* 3. HAL: pines, ADC, WDT, timebase */
	hal_init();
	sei();
	snprintf(buf, sizeof(buf),"halt_init iniciado OK");
	Oled96.terminalPrintln(buf);

	/* 4. Display: SPI + inicialización del ILI9341 */
	snprintf(buf, sizeof(buf),"Iniciando TFT");
	Oled96.terminalPrintln(buf);
	display.disp_x_size = 240;
	display.disp_y_size = 320;
	display.InitLCD(PORTRAIT);
	display.clrScr();
	//display.drawBitmap(0,0,240,150,1114112,1); // Imagen de fondo.raw
	snprintf(buf, sizeof(buf),"TFT iniciado OK");
	Oled96.terminalPrintln(buf);

	/* 5. Táctil: lectura de calibración (EEPROM o defaults) */
	snprintf(buf, sizeof(buf),"Tactil iniciando");
	Oled96.terminalPrintln(buf);
    if (!touch_cal_load()) {
	    /* Primer arranque: calibrar antes de entrar al superloop */
	    //touch_calibrate();
    }
    else {
	    /* Opcional: jumper de recalibración forzada */
	    if (recal_jumper_active()) {
		    //touch_calibrate();
	    }
	}	
	snprintf(buf, sizeof(buf),"Tactil calibrado OK");
	Oled96.terminalPrintln(buf);
	/* 6. Estado global */
	state_init();
	snprintf(buf, sizeof(buf),"Estado Global iniciado");
	Oled96.terminalPrintln(buf);

	/* 7. Scheduler */
	scheduler_init();
    snprintf(buf, sizeof(buf),"Tareas iniciadas");
    Oled96.terminalPrintln(buf);
	/* 8. Pantalla inicial: enter() pinta el bitmap + placeholders */
	screen_switch(&screen_main);
	snprintf(buf, sizeof(buf),"Pnatalla Inicial, sistema listo");
	Oled96.terminalPrintln(buf);
	display.clrScr();
	display.drawBitmap(0,0,240,320,1114112,1); // Imagen de fondo.raw
	
}

void app_run(void){
	for (;;) {
		scheduler_tick(millis());
		hal_wdt_kick();
	}
}

int main(void){
	hal_wdt_kick();
	app_init();
	sei();          /* interrupciones activas para timebase y UART */
	app_run();
	
	/*
	Reloj.system_clocks_init();
	Tactil.TCInit();
	hal_init();
	display.InitLCD(PORTRAIT);
	display.clrScr();
    display.clrScr();
    display.setFont(font8x12);
    display.setBackColor(VGA_BLACK);	
	*/
	return 0;
}


