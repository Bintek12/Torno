#include <avr/io.h>
#include <util/delay.h>
#include "classSSD1306.h"
#include "classClock.h"


classClock reloj;
// (ya sabes que necesitas tu clock_init_32MHz() antes de tocar el OLED)
extern void clock_init_32MHz(void);

classSSD1306 Oled96;

int main(void) {
	//clock_init_32MHz();
   reloj.system_clocks_init();
   Oled96.OledInit();
   Oled96.clear();
   Oled96.show();
   _delay_ms(500);

   // Dibujar 'A', 'B', 'C' directamente en la zona azul, sin terminal
   Oled96.drawChar('A', 0,  56);   // fila 7 (última azul)
   Oled96.drawChar('B', 16, 56);
   Oled96.drawChar('C', 32, 56);
   Oled96.drawChar('1', 48, 56);
   Oled96.drawChar('2', 64, 56);
   Oled96.show();

  // while (1) { } 
	//Oled96.terminalClear();  // limpia solo la zona azul y la muestra

	Oled96.terminalPrintln("Sistema listo");
	Oled96.terminalPrintf("Uptime: %lu s", 145896);

	// Frase larga ? wrap automático en varias líneas con scroll
	Oled96.terminalPrintln("WiFi OK, IP 192.168.1.42, RSSI -55 dBm");
    _delay_ms(1000);
	//while (1) {
	//	_delay_ms(1000);
	//}
	
}