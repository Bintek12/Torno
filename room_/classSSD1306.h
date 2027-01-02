#ifndef CLASSSSD1306_H
#define CLASSSSD1306_H

#include <stdint.h>

// ---- Geometría ----
#define SSD1306_WIDTH      128
#define SSD1306_HEIGHT     64
#define SSD1306_BUFFERSIZE ((SSD1306_WIDTH * SSD1306_HEIGHT) / 8)

// ---- Dirección I2C (8 bits) ----
//  0x78 = 7-bit 0x3C << 1  (SA0 = GND)
//  0x7A = 7-bit 0x3D << 1  (SA0 = VCC)
#define SSD1306_I2C_ADDR   0x78

// ---- Comandos SSD1306 ----
#define SSD1306_SETCONTRAST         0x81
#define SSD1306_DISPLAYALLON_RESUME 0xA4
#define SSD1306_DISPLAYALLON        0xA5
#define SSD1306_NORMALDISPLAY       0xA6
#define SSD1306_INVERTDISPLAY       0xA7
#define SSD1306_DISPLAYOFF          0xAE
#define SSD1306_DISPLAYON           0xAF
#define SSD1306_SETDISPLAYOFFSET    0xD3
#define SSD1306_SETCOMPINS          0xDA
#define SSD1306_SETVCOMDETECT       0xDB
#define SSD1306_SETDISPLAYCLOCKDIV  0xD5
#define SSD1306_SETPRECHARGE        0xD9
#define SSD1306_SETMULTIPLEX        0xA8
#define SSD1306_SETLOWCOLUMN        0x00
#define SSD1306_SETHIGHCOLUMN       0x10
#define SSD1306_SETSTARTLINE        0x40
#define SSD1306_MEMORYMODE          0x20
#define SSD1306_COLUMNADDR          0x21
#define SSD1306_PAGEADDR            0x22
#define SSD1306_COMSCANINC          0xC0
#define SSD1306_COMSCANDEC          0xC8
#define SSD1306_SEGREMAP            0xA0
#define SSD1306_CHARGEPUMP          0x8D
#define SSD1306_SWITCHCAPVCC        0x02
#define SSD1306_NOP                 0xE3
#define SSD1306_SETSTARTPAGE        0xB0

// ---- Zona del terminal: SOLO páginas azules (2..7) ----
//   Páginas 0-1 ? amarillo  (Y = 0..15)
//   Páginas 2-7 ? azul      (Y = 16..63)  ? 6 líneas de texto de 8 px
#define TERM_FIRST_PAGE   2
#define TERM_LAST_PAGE    7
#define TERM_PAGES        (TERM_LAST_PAGE - TERM_FIRST_PAGE + 1)   // 6
#define TERM_COLS         16                                       // 128 / 8 px

class classSSD1306 {
	public:
	classSSD1306();

	void OledInit(void);
	void sendFramebuffer(uint8_t *buffer);
	void OLED_write(void);
	void invert(uint8_t inverted);

	void drawBuffer(const uint8_t *buffer);
	void drawPixel(uint8_t pos_x, uint8_t pos_y);
	void drawVLine(uint8_t x, uint8_t y, uint8_t length);
	void drawHLine(uint8_t x, uint8_t y, uint8_t length);
	void drawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
	void drawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t fill);
	void drawChar(uint8_t character, int16_t x, int16_t y);
	void drawString(char *str, int16_t x, int16_t y);
	void drawBitmap(int16_t x, int16_t y, const uint8_t bitmap[], int16_t w, int16_t h);
	void drawXBitmap(int16_t x, int16_t y, const uint8_t bitmap[], int16_t w, int16_t h);

	void clear();
	void show();

	void OLED_lscroll(char start, char stop);
	void OLED_rscroll(char start, char stop);
	void OLED_stopscroll();

	// ---- Terminal (solo zona azul, 6 líneas × 16 columnas) ----
	void terminalClear(void);
	void terminalPrintln(const char *str);
	void terminalPrintf(const char *fmt, ...);

	private:
	uint8_t m_col;
	uint8_t m_row;
	uint8_t m_colOffset;
	uint8_t buffer_index;
	uint8_t buffer[SSD1306_BUFFERSIZE];

	// ---- Bit-bang I2C (SDA = PE0, SCL = PE1) ----
	void bb_init(void);
	void bb_start(void);
	void bb_stop(void);
	uint8_t bb_write_byte(uint8_t b);

	// ---- Envío de bajo nivel ----
	void sendCommand(uint8_t command);
	void sendData(uint8_t data);
	void sendBlueZone(void);

	// ---- Cursor ----
	void setRow(uint8_t row);
	void setCol(uint8_t col);
	void setCursor(uint8_t col, uint8_t row);

	// ---- Terminal internos ----
	void terminalScroll(void);
	void terminalPutLine(const char *line);
};

#endif