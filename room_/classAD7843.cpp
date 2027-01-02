/* 
* classAD7843.cpp
*
* Created: 06/02/2015 21:05:21
* Author: Vaio
*/


#include "classAD7843.h"

// default constructor
classAD7843::classAD7843()
{
} //classAD7843


void classAD7843::TCInit(void)
{
	
    PORTD.DIRSET = TP_CS | TP_SDI | TP_CLK;
	PORTD.DIRCLR = TP_PEN | TP_SDO;
    PORTD.OUTSET = TP_CS ;
	PORTD.PIN3CTRL=PORT_OPC_PULLUP_gc | PORT_ISC_FALLING_gc;
	TP_CS_HIGH();
	TP_CLK_LOW();
	TP_SDI_LOW();
}


// ads_rd():
// A bit-banged implementation of the SPI access for AD7843...
// Slow and steady gets the job done!
//

int16_t   classAD7843::ad7843_read(uint8_t ads_ctl)
{
	uint16_t bit, val;

	TP_CLK_LOW();
	TP_CS_LOW();

	for(bit = 0x80;bit != 0;bit >>= 1) {
		if (ads_ctl & bit)
		{
			TP_SDI_HIGH();
		}
		else
		{
			TP_SDI_LOW();
		
		}

		TP_CLK_HIGH();
		_delay_us(1);
		TP_CLK_LOW();
		_delay_us(1);//clk a 500 kHz
	}

	val = 0;
	for(bit = 0x8000;bit != 0;bit >>= 1)
	 {
		TP_CLK_HIGH();
		if (getTP_SDO())
		val |= bit;
		_delay_us(1);
		TP_CLK_LOW();
		_delay_us(1);
	}

	TP_CLK_LOW();
	_delay_us(1);
	TP_CS_HIGH();
	return(val);
}

unsigned int classAD7843::raw_valid(uint16_t rx, uint16_t ry)
{
	/* 1) Rechazar fuera de rango del panel */
	if (rx < RAW_MIN || rx > RAW_MAX) return 0;
	if (ry < RAW_MIN || ry > RAW_MAX) return 0;

	/* 2) Rechazar la zona de reposo (idle) — requiere AMBOS ejes cerca */
	uint16_t dx = (rx > IDLE_RX_BASE) ? (rx - IDLE_RX_BASE) : (IDLE_RX_BASE - rx);
	uint16_t dy = (ry > IDLE_RY_BASE) ? (ry - IDLE_RY_BASE) : (IDLE_RY_BASE - ry);
	if (dx < IDLE_TOL && dy < IDLE_TOL) return 0;

	return 1;
}
/*
unsigned int classAD7843::raw_valid(uint16_t rx, uint16_t ry)
{
	// 1) PENIRQ manda: sin toque físico ? rechazar SIEMPRE
	if (!TCIsPenOn()) return 0;

	// 2) Excluir valores cerca de la saturación (511 / 642 = "no tocado")
	if (rx < RAW_MIN || rx > RAW_MAX) return 0;
	if (ry < RAW_MIN || ry > RAW_MAX) return 0;

	return 1;
}
*/
unsigned int classAD7843::TCGetX(void) //call this after TCRead() to get X value
{
	uint16_t temp;
	temp = ad7843_read(0xD2);
	return temp /(AD7843_MAX_XVAL / PIXELS_X);
}

unsigned int classAD7843::TCGetY(void) //call this after TCRead() to get Y value
{
	uint16_t temp;
	temp = ad7843_read(0x92);
	return temp /(AD7843_MAX_YVAL / PIXELS_Y);
}

unsigned char classAD7843::TCIsPenOn(void) //TC_PEN_PIN is 0 when the screen is pressed
{
	return ((PORTD.IN & TP_PEN)>0) ? 0 : 1;
}


bool classAD7843::Boton_agua(void)
{
	if(TCGetX()>0 && TCGetX()<240)
	  if(TCGetY()>10 && TCGetY()<71)
	    return true;
	return false;	
}



// default destructor
classAD7843::~classAD7843()
{
} //~classAD7843
