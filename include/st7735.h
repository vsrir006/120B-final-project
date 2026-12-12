#ifndef ST7735_H
#define ST7735_H

// 1.8" 128x160 RGB TFT (ST7735 / ST7735S controller)


#include <avr/io.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#include <stdint.h>
#include "helper.h"
#include "spiAVR.h"

#define LCD_CS_PIN     PORTB2
#define LCD_A0_PIN     PORTD3
#define LCD_RESET_PIN  PORTD2


#define ST_SWRESET  0x01
#define ST_SLPOUT   0x11
#define ST_NORON    0x13
#define ST_INVOFF   0x20
#define ST_DISPON   0x29
#define ST_CASET    0x2A
#define ST_RASET    0x2B
#define ST_RAMWR    0x2C
#define ST_MADCTL   0x36
#define ST_COLMOD   0x3A

#define LCD_WIDTH   160
#define LCD_HEIGHT  128


#define LCD_MADCTL_LANDSCAPE 0xA8


#define LCD_X_OFFSET 0
#define LCD_Y_OFFSET 0

#define RGB565(r, g, b) ((uint16_t)((((uint16_t)(r) & 0xF8) << 8) | (((uint16_t)(g) & 0xFC) << 3) | ((uint16_t)(b) >> 3)))
#define LCD_BLACK   0x0000
#define LCD_WHITE   0xFFFF
#define LCD_RED     0xF800
#define LCD_GREEN   0x07E0
#define LCD_BLUE    0x001F
#define LCD_YELLOW  0xFFE0
#define LCD_GRAY    0x8410
#define LCD_DKGRAY  0x4208



void HardwareReset() {
    PORTD = SetBit(PORTD, LCD_RESET_PIN, 1);
    _delay_ms(10);
    PORTD = SetBit(PORTD, LCD_RESET_PIN, 0);
    _delay_ms(200);
    PORTD = SetBit(PORTD, LCD_RESET_PIN, 1);
    _delay_ms(200);
}


void Send_Command(unsigned char command) {
    PORTD = SetBit(PORTD, LCD_A0_PIN, 0);
    PORTB = SetBit(PORTB, LCD_CS_PIN, 0);
    SPI_SEND(command);
    PORTB = SetBit(PORTB, LCD_CS_PIN, 1);
}


void Send_Data(unsigned char data) {
    PORTD = SetBit(PORTD, LCD_A0_PIN, 1);
    PORTB = SetBit(PORTB, LCD_CS_PIN, 0);
    SPI_SEND(data);
    PORTB = SetBit(PORTB, LCD_CS_PIN, 1);
}


void LCD_BeginData() {
    PORTD = SetBit(PORTD, LCD_A0_PIN, 1);
    PORTB = SetBit(PORTB, LCD_CS_PIN, 0);
}

void LCD_EndData() {
    PORTB = SetBit(PORTB, LCD_CS_PIN, 1);
}


void LCD_PushColor(unsigned short color) {
    SPI_SEND(color >> 8);
    SPI_SEND(color & 0xFF);
}



void ST7735_init() {
    DDRD = SetBit(DDRD, LCD_A0_PIN, 1);
    DDRD = SetBit(DDRD, LCD_RESET_PIN, 1);
    PORTB = SetBit(PORTB, LCD_CS_PIN, 1);
    SPI_INIT();
#ifdef LCD_SPI_SLOW
    SPCR |= (1 << SPR0);
#endif

    HardwareReset();
    Send_Command(ST_SWRESET);
    _delay_ms(150);
    Send_Command(ST_SLPOUT);
    _delay_ms(255);


    Send_Command(0xB1); Send_Data(0x01); Send_Data(0x2C); Send_Data(0x2D);
    Send_Command(0xB2); Send_Data(0x01); Send_Data(0x2C); Send_Data(0x2D);
    Send_Command(0xB3); Send_Data(0x01); Send_Data(0x2C); Send_Data(0x2D);
                        Send_Data(0x01); Send_Data(0x2C); Send_Data(0x2D);
    Send_Command(0xB4); Send_Data(0x07);


    Send_Command(0xC0); Send_Data(0xA2); Send_Data(0x02); Send_Data(0x84);
    Send_Command(0xC1); Send_Data(0xC5);
    Send_Command(0xC2); Send_Data(0x0A); Send_Data(0x00);
    Send_Command(0xC3); Send_Data(0x8A); Send_Data(0x2A);
    Send_Command(0xC4); Send_Data(0x8A); Send_Data(0xEE);
    Send_Command(0xC5); Send_Data(0x0E);

    Send_Command(ST_INVOFF);
    Send_Command(ST_MADCTL); Send_Data(LCD_MADCTL_LANDSCAPE);
    Send_Command(ST_COLMOD); Send_Data(0x05);

    unsigned char gp[] = {0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D, 0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10};
    unsigned char gn[] = {0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D, 0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10};
    Send_Command(0xE0); for (unsigned char i = 0; i < 16; i++) Send_Data(gp[i]);
    Send_Command(0xE1); for (unsigned char i = 0; i < 16; i++) Send_Data(gn[i]);

    Send_Command(ST_NORON);
    _delay_ms(10);
    Send_Command(ST_DISPON);
    _delay_ms(100);
}



void LCD_SetWindow(unsigned char xs, unsigned char ys, unsigned char xe, unsigned char ye) {
    Send_Command(ST_CASET);
    Send_Data(0x00); Send_Data(xs + LCD_X_OFFSET);
    Send_Data(0x00); Send_Data(xe + LCD_X_OFFSET);
    Send_Command(ST_RASET);
    Send_Data(0x00); Send_Data(ys + LCD_Y_OFFSET);
    Send_Data(0x00); Send_Data(ye + LCD_Y_OFFSET);
    Send_Command(ST_RAMWR);
}

void LCD_FillRect(int x, int y, int w, int h, unsigned short color) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > LCD_WIDTH)  w = LCD_WIDTH  - x;
    if (y + h > LCD_HEIGHT) h = LCD_HEIGHT - y;
    if (w <= 0 || h <= 0) return;

    LCD_SetWindow(x, y, x + w - 1, y + h - 1);
    LCD_BeginData();
    for (unsigned int n = (unsigned int)w * h; n > 0; n--) LCD_PushColor(color);
    LCD_EndData();
}

void LCD_DrawPixel(int x, int y, unsigned short color)      { LCD_FillRect(x, y, 1, 1, color); }
void LCD_HLine(int x, int y, int len, unsigned short color) { LCD_FillRect(x, y, len, 1, color); }
void LCD_VLine(int x, int y, int len, unsigned short color) { LCD_FillRect(x, y, 1, len, color); }

void LCD_DrawRect(int x, int y, int w, int h, unsigned short color) {
    LCD_HLine(x, y, w, color);
    LCD_HLine(x, y + h - 1, w, color);
    LCD_VLine(x, y, h, color);
    LCD_VLine(x + w - 1, y, h, color);
}

void LCD_DrawCircle(int cx, int cy, int r, unsigned short color) {
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        LCD_DrawPixel(cx + x, cy + y, color); LCD_DrawPixel(cx - x, cy + y, color);
        LCD_DrawPixel(cx + x, cy - y, color); LCD_DrawPixel(cx - x, cy - y, color);
        LCD_DrawPixel(cx + y, cy + x, color); LCD_DrawPixel(cx - y, cy + x, color);
        LCD_DrawPixel(cx + y, cy - x, color); LCD_DrawPixel(cx - y, cy - x, color);
        y++;
        if (err < 0) { err += 2 * y + 1; }
        else         { x--; err += 2 * (y - x) + 1; }
    }
}


void LCD_SetMADCTL(unsigned char value) {
    Send_Command(ST_MADCTL);
    Send_Data(value);
}


void LCD_FillScreen(unsigned short color) { LCD_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color); }


// lookup table for chars 

static const unsigned char LCD_font5x7[] PROGMEM = {
    0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x5F,0x00,0x00, 0x00,0x07,0x00,0x07,0x00, 0x14,0x7F,0x14,0x7F,0x14, //  !"#
    0x24,0x2A,0x7F,0x2A,0x12, 0x23,0x13,0x08,0x64,0x62, 0x36,0x49,0x55,0x22,0x50, 0x00,0x05,0x03,0x00,0x00, // $%&'
    0x00,0x1C,0x22,0x41,0x00, 0x00,0x41,0x22,0x1C,0x00, 0x08,0x2A,0x1C,0x2A,0x08, 0x08,0x08,0x3E,0x08,0x08, // ()*+
    0x00,0x50,0x30,0x00,0x00, 0x08,0x08,0x08,0x08,0x08, 0x00,0x60,0x60,0x00,0x00, 0x20,0x10,0x08,0x04,0x02, // ,-./
    0x3E,0x51,0x49,0x45,0x3E, 0x00,0x42,0x7F,0x40,0x00, 0x42,0x61,0x51,0x49,0x46, 0x21,0x41,0x45,0x4B,0x31, // 0123
    0x18,0x14,0x12,0x7F,0x10, 0x27,0x45,0x45,0x45,0x39, 0x3C,0x4A,0x49,0x49,0x30, 0x01,0x71,0x09,0x05,0x03, // 4567
    0x36,0x49,0x49,0x49,0x36, 0x06,0x49,0x49,0x29,0x1E, 0x00,0x36,0x36,0x00,0x00, 0x00,0x56,0x36,0x00,0x00, // 89:;
    0x08,0x14,0x22,0x41,0x00, 0x14,0x14,0x14,0x14,0x14, 0x00,0x41,0x22,0x14,0x08, 0x02,0x01,0x51,0x09,0x06, // <=>?
    0x32,0x49,0x79,0x41,0x3E, 0x7E,0x11,0x11,0x11,0x7E, 0x7F,0x49,0x49,0x49,0x36, 0x3E,0x41,0x41,0x41,0x22, // @ABC
    0x7F,0x41,0x41,0x22,0x1C, 0x7F,0x49,0x49,0x49,0x41, 0x7F,0x09,0x09,0x01,0x01, 0x3E,0x41,0x41,0x51,0x32, // DEFG
    0x7F,0x08,0x08,0x08,0x7F, 0x00,0x41,0x7F,0x41,0x00, 0x20,0x40,0x41,0x3F,0x01, 0x7F,0x08,0x14,0x22,0x41, // HIJK
    0x7F,0x40,0x40,0x40,0x40, 0x7F,0x02,0x04,0x02,0x7F, 0x7F,0x04,0x08,0x10,0x7F, 0x3E,0x41,0x41,0x41,0x3E, // LMNO
    0x7F,0x09,0x09,0x09,0x06, 0x3E,0x41,0x51,0x21,0x5E, 0x7F,0x09,0x19,0x29,0x46, 0x46,0x49,0x49,0x49,0x31, // PQRS
    0x01,0x01,0x7F,0x01,0x01, 0x3F,0x40,0x40,0x40,0x3F, 0x1F,0x20,0x40,0x20,0x1F, 0x7F,0x20,0x18,0x20,0x7F, // TUVW
    0x63,0x14,0x08,0x14,0x63, 0x03,0x04,0x78,0x04,0x03, 0x61,0x51,0x49,0x45,0x43                             // XYZ
};

void LCD_DrawChar(int x, int y, char ch, unsigned short fg, unsigned short bg) {
    if (ch >= 'a' && ch <= 'z') ch -= 32;
    if (ch < ' ' || ch > 'Z') ch = '?';
    if (x < 0 || y < 0 || x + 6 > LCD_WIDTH || y + 8 > LCD_HEIGHT) return;

    const unsigned char *glyph = LCD_font5x7 + (ch - ' ') * 5;
    LCD_SetWindow(x, y, x + 5, y + 7);
    LCD_BeginData();
    for (unsigned char row = 0; row < 8; row++) {
        for (unsigned char col = 0; col < 6; col++) {
            unsigned char bits = (col < 5) ? pgm_read_byte(glyph + col) : 0;
            LCD_PushColor(((bits >> row) & 1) ? fg : bg);
        }
    }
    LCD_EndData();
}

void LCD_DrawString(int x, int y, const char *str, unsigned short fg, unsigned short bg) {
    while (*str) { LCD_DrawChar(x, y, *str++, fg, bg); x += 6; }
}


void LCD_DrawInt(int x, int y, long value, unsigned char width, unsigned short fg, unsigned short bg) {
    char buf[12];
    unsigned char n = 0;
    unsigned char neg = 0;
    unsigned long v;

    if (value < 0) { neg = 1; v = (unsigned long)(-value); }
    else           { v = (unsigned long)value; }

    do { buf[n++] = '0' + (v % 10); v /= 10; } while (v && n < 11);
    if (neg && n < 11) buf[n++] = '-';

    while (n) { LCD_DrawChar(x, y, buf[--n], fg, bg); x += 6; width = width ? width - 1 : 0; }
    while (width--) { LCD_DrawChar(x, y, ' ', fg, bg); x += 6; }
}


void LCD_DrawTenths(int x, int y, long tenths, unsigned char width, unsigned short fg, unsigned short bg) {
    unsigned char used = 0;
    if (tenths < 0) { LCD_DrawChar(x, y, '-', fg, bg); x += 6; used++; tenths = -tenths; }

    long whole = tenths / 10;
    long t = whole;
    unsigned char digits = 0;
    do { digits++; t /= 10; } while (t);

    LCD_DrawInt(x, y, whole, 0, fg, bg);                      x += digits * 6;
    LCD_DrawChar(x, y, '.', fg, bg);                          x += 6;
    LCD_DrawChar(x, y, (char)('0' + tenths % 10), fg, bg);    x += 6;
    used += digits + 2;

    while (width > used) { LCD_DrawChar(x, y, ' ', fg, bg); x += 6; width--; }
}



void LCD_TestPattern() {
    LCD_FillRect(0,  0, LCD_WIDTH, 43, LCD_RED);
    LCD_FillRect(0, 43, LCD_WIDTH, 43, LCD_GREEN);
    LCD_FillRect(0, 86, LCD_WIDTH, 42, LCD_BLUE);
    LCD_DrawRect(0, 0, LCD_WIDTH, LCD_HEIGHT, LCD_WHITE);
    LCD_FillRect(4, 4, 10, 10, LCD_WHITE);
    LCD_DrawString(6, 116, "SCREEN OK", LCD_WHITE, LCD_BLUE);
}

#endif
