#include "classSSD1306.h"
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "fonts.h"          // declara simpleFont[][8] en PROGMEM

// ============================================================================
//  Constructor
// ============================================================================
classSSD1306::classSSD1306() {
	m_col        = 0;
	m_row        = 0;
	m_colOffset  = 0;
	buffer_index = 0;
	this->clear();
}

// ============================================================================
//  Bit-bang I2C — SDA = PE0, SCL = PE1
// ============================================================================
#define SDA_L()  (PORTE.OUTCLR = PIN0_bm)
#define SDA_H()  (PORTE.OUTSET = PIN0_bm)
#define SCL_L()  (PORTE.OUTCLR = PIN1_bm)
#define SCL_H()  (PORTE.OUTSET = PIN1_bm)
#define SDA_IN() ((PORTE.IN & PIN0_bm) ? 1 : 0)

static inline void bb_delay(void) { _delay_us(5); }   // ~100 kHz @ 32 MHz

void classSSD1306::bb_init(void) {
	PORTE.DIRSET   = PIN0_bm | PIN1_bm;
	PORTE.OUTSET   = PIN0_bm | PIN1_bm;
	PORTE.PIN0CTRL = PORT_OPC_WIREDANDPULL_gc;        // SDA
	PORTE.PIN1CTRL = PORT_OPC_WIREDANDPULL_gc;        // SCL
	_delay_us(50);
}

void classSSD1306::bb_start(void) {
	SDA_H(); bb_delay();
	SCL_H(); bb_delay();
	SDA_L(); bb_delay();      // START: SDA cae con SCL alto
	SCL_L(); bb_delay();
}

void classSSD1306::bb_stop(void) {
	SDA_L(); bb_delay();
	SCL_H(); bb_delay();
	SDA_H(); bb_delay();      // STOP: SDA sube con SCL alto
}

uint8_t classSSD1306::bb_write_byte(uint8_t b) {
	for (uint8_t i = 0; i < 8; i++) {
		if (b & 0x80) SDA_H(); else SDA_L();
		b <<= 1;
		bb_delay();
		SCL_H(); bb_delay();
		SCL_L(); bb_delay();
	}
	// Ciclo de ACK
	SDA_H(); bb_delay();
	SCL_H(); bb_delay();
	uint8_t ack = (SDA_IN() == 0) ? 1 : 0;
	SCL_L(); bb_delay();
	return ack;
}

// ============================================================================
//  Envío de comandos y datos
// ============================================================================
void classSSD1306::sendCommand(uint8_t command) {
	bb_start();
	bb_write_byte(SSD1306_I2C_ADDR);
	bb_write_byte(0x00);                 // control byte = comando
	bb_write_byte(command);
	bb_stop();
}

void classSSD1306::sendData(uint8_t data) {
	bb_start();
	bb_write_byte(SSD1306_I2C_ADDR);
	bb_write_byte(0x40);                 // control byte = datos
	bb_write_byte(data);
	bb_stop();
}

void classSSD1306::sendFramebuffer(uint8_t *buffer) {
	sendCommand(SSD1306_COLUMNADDR);
	sendCommand(0x00);
	sendCommand(0x7F);
	sendCommand(SSD1306_PAGEADDR);
	sendCommand(0x00);
	sendCommand(0x07);

	bb_start();
	bb_write_byte(SSD1306_I2C_ADDR);
	bb_write_byte(0x40);
	for (uint16_t i = 0; i < SSD1306_BUFFERSIZE; i++) {
		bb_write_byte(buffer[i]);
	}
	bb_stop();
}

void classSSD1306::OLED_write(void) {
	sendFramebuffer(buffer);
}

// Envía SOLO la zona azul (páginas 2..7 = 768 bytes) — más rápido
void classSSD1306::sendBlueZone(void) {
	sendCommand(SSD1306_COLUMNADDR);
	sendCommand(0x00);
	sendCommand(0x7F);
	sendCommand(SSD1306_PAGEADDR);
	sendCommand(TERM_FIRST_PAGE);
	sendCommand(TERM_LAST_PAGE);

	bb_start();
	bb_write_byte(SSD1306_I2C_ADDR);
	bb_write_byte(0x40);
	uint16_t start = TERM_FIRST_PAGE * SSD1306_WIDTH;
	uint16_t len   = TERM_PAGES * SSD1306_WIDTH;
	for (uint16_t i = 0; i < len; i++) {
		bb_write_byte(buffer[start + i]);
	}
	bb_stop();
}

// ============================================================================
//  OledInit — 128×64, incluye bb_init
// ============================================================================
void classSSD1306::OledInit(void) {
	bb_init();
	_delay_ms(50);

	sendCommand(SSD1306_DISPLAYOFF);

	sendCommand(SSD1306_SETDISPLAYCLOCKDIV);
	sendCommand(0x80);

	sendCommand(SSD1306_SETMULTIPLEX);
	sendCommand(0x3F);                 // 64 líneas

	sendCommand(SSD1306_SETDISPLAYOFFSET);
	sendCommand(0x00);

	sendCommand(SSD1306_SETSTARTLINE | 0x00);

	sendCommand(SSD1306_CHARGEPUMP);
	sendCommand(0x14);

	sendCommand(SSD1306_MEMORYMODE);
	sendCommand(0x00);

	sendCommand(SSD1306_SEGREMAP | 0x01);

	sendCommand(SSD1306_COMSCANDEC);

	sendCommand(SSD1306_SETCOMPINS);
	sendCommand(0x12);                 // 128×64

	sendCommand(SSD1306_SETCONTRAST);
	sendCommand(0xCF);

	sendCommand(SSD1306_SETPRECHARGE);
	sendCommand(0xF1);

	sendCommand(SSD1306_SETVCOMDETECT);
	sendCommand(0x40);

	sendCommand(SSD1306_DISPLAYALLON_RESUME);

	sendCommand(SSD1306_NORMALDISPLAY);

	sendCommand(SSD1306_DISPLAYON);
}

// ============================================================================
//  invert, scroll
// ============================================================================
void classSSD1306::invert(uint8_t inverted) {
	if (inverted) sendCommand(SSD1306_INVERTDISPLAY);
	else          sendCommand(SSD1306_NORMALDISPLAY);
}

void classSSD1306::OLED_lscroll(char start, char stop) {
	sendCommand(0x27);
	sendCommand(0x00); sendCommand(start);
	sendCommand(0x00); sendCommand(stop);
	sendCommand(0x00); sendCommand(0xFF);
	sendCommand(0x2F);
}

void classSSD1306::OLED_rscroll(char start, char stop) {
	sendCommand(0x26);
	sendCommand(0x00); sendCommand(start);
	sendCommand(0x00); sendCommand(stop);
	sendCommand(0x00); sendCommand(0xFF);
	sendCommand(0x2F);
}

void classSSD1306::OLED_stopscroll() {
	sendCommand(0x2E);
}

// ============================================================================
//  Bitmaps y primitivas de dibujo
// ============================================================================
void classSSD1306::drawBitmap(int16_t x, int16_t y,
const uint8_t bitmap[], int16_t w, int16_t h) {
	int16_t byteWidth = (w + 7) / 8;
	uint8_t byte = 0;
	for (int16_t j = 0; j < h; j++, y++) {
		for (int16_t i = 0; i < w; i++) {
			if (i & 7) byte <<= 1;
			else byte = pgm_read_byte(&bitmap[j * byteWidth + i / 8]);
			if (byte & 0x80) drawPixel(x + i, y);
		}
	}
}

void classSSD1306::drawXBitmap(int16_t x, int16_t y,
const uint8_t bitmap[], int16_t w, int16_t h) {
	int16_t byteWidth = (w + 7) / 8;
	uint8_t byte = 0;
	for (int16_t j = 0; j < h; j++, y++) {
		for (int16_t i = 0; i < w; i++) {
			if (i & 7) byte >>= 1;
			else byte = pgm_read_byte(&bitmap[j * byteWidth + i / 8]);
			if (byte & 0x01) drawPixel(x + i, y);
		}
	}
}

void classSSD1306::drawBuffer(const uint8_t *progmem_buffer) {
	uint8_t current_byte;
	for (uint8_t y_pos = 0; y_pos < 64; y_pos++) {
		for (uint8_t x_pos = 0; x_pos < 128; x_pos++) {
			current_byte = pgm_read_byte(progmem_buffer + y_pos * 16 + x_pos / 8);
			if (current_byte & (128 >> (x_pos & 7))) {
				this->drawPixel(x_pos, y_pos);
			}
		}
	}
}

void classSSD1306::drawPixel(uint8_t pos_x, uint8_t pos_y) {
	if (pos_x >= SSD1306_WIDTH || pos_y >= SSD1306_HEIGHT) return;
	this->buffer[pos_x + (pos_y / 8) * SSD1306_WIDTH] |= (1 << (pos_y & 7));
}

void classSSD1306::drawVLine(uint8_t x, uint8_t y, uint8_t length) {
	for (uint8_t i = 0; i < length; ++i) drawPixel(x, i + y);
}

void classSSD1306::drawHLine(uint8_t x, uint8_t y, uint8_t length) {
	for (uint8_t i = 0; i < length; ++i) drawPixel(i + x, y);
}

void classSSD1306::drawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2) {
	uint8_t length = x2 - x1 + 1;
	uint8_t height = y2 - y1;
	drawHLine(x1, y1, length);
	drawHLine(x1, y2, length);
	drawVLine(x1, y1, height);
	drawVLine(x2, y1, height);
}

void classSSD1306::drawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t fill) {
	if (!fill) {
		drawRectangle(x1, y1, x2, y2);
		} else {
		uint8_t length = x2 - x1 + 1;
		uint8_t height = y2 - y1;
		for (int x = 0; x < length; ++x) {
			for (int y = 0; y <= height; ++y) {
				drawPixel(x1 + x, y + y1);
			}
		}
	}
}

void classSSD1306::clear(void) {
	for (uint16_t i = 0; i < SSD1306_BUFFERSIZE; i++) buffer[i] = 0x00;
}

// ============================================================================
//  drawChar — con simpleFont[][8] (column-major, LSB = píxel superior)
// ============================================================================
void classSSD1306::drawChar(uint8_t character, int16_t x, int16_t y) {
	if (character < 0x20 || character > 0x7E) return;

	uint8_t table_offset = character - 0x20;   // índice de fila, NO *8

	for (uint8_t i = 0; i < 8; i++) {
		uint8_t line = pgm_read_byte(&simpleFont[table_offset][i]);
		for (uint8_t j = 0; j < 8; j++, line >>= 1) {
			if (line & 1) drawPixel(x + i, y + j);
		}
	}
}

// ============================================================================
//  drawString — wrap real de línea (starty += 8)
// ============================================================================
void classSSD1306::drawString(char *str, int16_t x, int16_t y) {
	int16_t pos = 0;
	char character = str[pos++];
	int16_t startx = x;
	int16_t starty = y;
	while (character != '\0') {
		drawChar(character, startx, starty);
		startx += 8;
		if (startx + 8 > 128) {
			startx = 0;
			starty += 8;
		}
		character = str[pos++];
	}
}

// ============================================================================
//  Cursor (compatibilidad — no lo usa el terminal)
// ============================================================================
void classSSD1306::setRow(uint8_t row) {
	if (row >= SSD1306_HEIGHT / 8) return;
	m_row = row;
	sendCommand(SSD1306_SETSTARTPAGE | row);
}

void classSSD1306::setCol(uint8_t col) {
	if (col >= SSD1306_WIDTH) return;
	m_col = col;
	col += m_colOffset;
	sendCommand(SSD1306_SETLOWCOLUMN | (col & 0x0F));
	sendCommand(SSD1306_SETHIGHCOLUMN | (col >> 4));
}

void classSSD1306::setCursor(uint8_t col, uint8_t row) {
	setCol(col);
	setRow(row);
}

// ============================================================================
//  show — envía todo el framebuffer (páginas 0..7)
// ============================================================================
void classSSD1306::show() {
	sendFramebuffer(buffer);
}

// ============================================================================
//  TERMINAL — opera SOLO en páginas 2..7 (zona azul)
// ============================================================================

// Limpia la zona azul del buffer y la refresca en el display
void classSSD1306::terminalClear(void) {
	uint16_t start = TERM_FIRST_PAGE * SSD1306_WIDTH;
	uint16_t len   = TERM_PAGES * SSD1306_WIDTH;
	memset(&buffer[start], 0, len);
	sendBlueZone();
}

// Sube una línea dentro de la zona azul (páginas 3..7 ? 2..6) y limpia la 7
void classSSD1306::terminalScroll(void) {
	memmove(&buffer[TERM_FIRST_PAGE * SSD1306_WIDTH],
	&buffer[(TERM_FIRST_PAGE + 1) * SSD1306_WIDTH],
	(TERM_PAGES - 1) * SSD1306_WIDTH);
	memset(&buffer[TERM_LAST_PAGE * SSD1306_WIDTH], 0, SSD1306_WIDTH);
}

// Dibuja UNA línea (sin refresco) en el buffer, en la última fila azul
void classSSD1306::terminalPutLine(const char *line) {
	const uint8_t Y_BOTTOM = TERM_LAST_PAGE * 8;   // Y = 56

	terminalScroll();

	char tmp[TERM_COLS + 1];
	strncpy(tmp, line, TERM_COLS);
	tmp[TERM_COLS] = '\0';

	drawString(tmp, 0, Y_BOTTOM);
}

// Escribe texto con wrap automático y scroll; refresca la zona azul UNA vez
void classSSD1306::terminalPrintln(const char *str) {
	char chunk[TERM_COLS + 1];

	if (!str) return;

	uint8_t col = 0;

	while (*str) {
		if (*str == '\n') {
			chunk[col] = '\0';
			terminalPutLine(chunk);
			col = 0;
			str++;
			continue;
		}
		if (*str == '\r') { str++; continue; }

		chunk[col++] = *str++;

		if (col >= TERM_COLS) {
			chunk[col] = '\0';
			terminalPutLine(chunk);
			col = 0;
		}
	}

	chunk[col] = '\0';
	terminalPutLine(chunk);

	sendBlueZone();
}

// Variante al estilo printf (sin soporte de %f en AVR: usar %d.%d manual)
void classSSD1306::terminalPrintf(const char *fmt, ...) {
	char buf[64];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	terminalPrintln(buf);
}