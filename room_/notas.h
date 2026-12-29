/*

Notas para que no te tropieces

PORT_t *: si tu avr/iox32a4u.h no define PORT_t (algunas instalaciones antiguas), cambia las firmas a volatile PORT_t * 
o usa directamente PORTD/PORTE dentro de las funciones. Todo lo demás compila igual.

TCD0_OVF_vect: si prefieres no tocar TCD0 (porque lo usas para PWM del ventilador, por ejemplo), cambia a TCC0_OVF_vect 
y TCC0 en timebase_init(). Los registros y valores son idénticos.

WDT_PER_gp y WDT_CTRL_VALUE: WDT_PER_gp = 2 es el estándar en XMEGA32A4U. Si el compilador se queja, sustituye la línea 
por #define WDT_CTRL_VALUE ((0x0Cu << 2) | WDT_ENABLE_bm | WDT_CEN_bm).

Reloj clock_init_32mhz(): no lo incluí porque ya lo tenías en tu proyecto. Asegúrate de llamarlo antes de 
hal_init() (el timebase_init() asume 32 MHz, y uart_init también).

PORT_OPC_PULLUP_gc existe en <avr/iox32a4u.h>. Si no aparece, es (0x03 << PORT_OPC_gp).

Al añadir un sensor digital nuevo: solo toca config.h (3 defines) y añade 3 líneas en 
task_sensors_dig (leer, comparar, marcar dirty). Nada más cambia.

Al añadir un actuador con botón: añade 3 defines a config.h, un hal_set_* de 1 línea en hal.c, 
una on_tap_* en touch.c, una entrada en la tabla zones[] y una función ui_draw_* en ui.c. 
El scheduler no se toca.
*/