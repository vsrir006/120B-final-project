#ifndef SCOPE_H
#define SCOPE_H




#include "st7735.h"

#define SC_BG     LCD_BLACK
#define SC_RET    RGB565(220, 220, 220)
#define SC_TEXT   RGB565(220, 220, 220)
#define SC_HP     LCD_RED
#define SC_AWR    LCD_BLUE
#define SC_EMPTY  LCD_DKGRAY
#define SC_PING   LCD_YELLOW


#define SC_CX         80
#define SC_CY         26
#define SC_CROSS      5

//  centre line
#define SC_DASH_TOP   (SC_CY + SC_CROSS + 3)
#define SC_DASH_BOT   118
#define SC_DASH_ON    3
#define SC_DASH_OFF   3


static const unsigned char sc_ranges[] = {8, 16, 24, 32, 36, 40, 44, 48};
#define SC_NUM_RANGES (sizeof(sc_ranges))
#define SC_RET_NUM    15
#define SC_RET_DEN    8

#define SC_TICK_GAP    5
#define SC_TICK_LEN    7
#define SC_TICK_SPACE  3
#define SC_LABEL_SPACE 3

#define SC_BAR_H      6
#define SC_HP_X       16
#define SC_HP_Y       1
#define SC_HP_W       52
#define SC_AWR_X      104
#define SC_AWR_Y      1
#define SC_AWR_W      54
#define SC_ENEMIES_X  148
#define SC_ENEMIES_Y  11
#define SC_RANGE_X    130
#define SC_RANGE_Y    120


#define SC_PLAY_TOP   20
#define SC_PLAY_BOT   118
#define SC_PING_R     2
int scope_range_y(unsigned char cm) {
    return SC_CY + (int)(((long)cm * SC_RET_NUM) / SC_RET_DEN);
}



static int sc_clx0, sc_cly0, sc_clx1, sc_cly1;

static void sc_fill(int x, int y, int w, int h, unsigned short c) {
    int x1 = x + w - 1, y1 = y + h - 1;
    if (x < sc_clx0) {
        x = sc_clx0;
    }
    if (y < sc_cly0){
        y = sc_cly0;
    }
    if (x1 > sc_clx1){ 
        x1 = sc_clx1;
    }
    if (y1 > sc_cly1) {
        y1 = sc_cly1;
    }
    if (x1 < x || y1 < y) {
        return;
    }
    LCD_FillRect(x, y, x1 - x + 1, y1 - y + 1, c);
}

static unsigned char sc_touches(int x, int y, int w, int h) {
    return !(x + w - 1 < sc_clx0 || x > sc_clx1 || y + h - 1 < sc_cly0 || y > sc_cly1);
}

static void sc_text(int x, int y, const char *s) {
    int w = 0;
    while (s[w]) w++;
    if (sc_touches(x, y, w * 6, 8)) {
        LCD_DrawString(x, y, s, SC_TEXT, SC_BG);
    }
}

static void sc_rect(int x, int y, int w, int h, unsigned short c) {
    sc_fill(x, y, w, 1, c);
    sc_fill(x, y + h - 1, w, 1, c);
    sc_fill(x, y, 1, h, c);
    sc_fill(x + w - 1, y, 1, h, c);
}

static void sc_draw(void) {

    sc_fill(SC_CX - SC_CROSS, SC_CY, 2 * SC_CROSS + 1, 1, SC_RET);
    sc_fill(SC_CX, SC_CY - SC_CROSS, 1, 2 * SC_CROSS + 1, SC_RET);


    for (int y = SC_DASH_TOP; y <= SC_DASH_BOT; y += SC_DASH_ON + SC_DASH_OFF)
        sc_fill(SC_CX, y, 1, SC_DASH_ON, SC_RET);


    const int in_l  = SC_CX - SC_TICK_GAP - SC_TICK_LEN;
    const int in_r  = SC_CX + SC_TICK_GAP + 1;
    const int out_l = in_l - SC_TICK_SPACE - SC_TICK_LEN;
    const int out_r = in_r + SC_TICK_LEN + SC_TICK_SPACE;

    for (unsigned char i = 0; i < SC_NUM_RANGES; i++) {
        unsigned char cm = sc_ranges[i];
        int y = scope_range_y(cm);

        sc_fill(in_l, y, SC_TICK_LEN, 1, SC_RET);
        sc_fill(in_r, y, SC_TICK_LEN, 1, SC_RET);
        if (cm % 8 == 0) {
            sc_fill(out_l, y, SC_TICK_LEN, 1, SC_RET);
            sc_fill(out_r, y, SC_TICK_LEN, 1, SC_RET);
        }


        if (cm % 8 == 0) {
            char buf[3];
            if (cm >= 10) { 
                buf[0] = '0' + cm / 10; buf[1] = '0' + cm % 10; buf[2] = 0; 
            }
            else{ 
                buf[0] = '0' + cm;      buf[1] = 0; 
            }
            int w = (cm >= 10 ? 2 : 1) * 6;
            sc_text(out_l - SC_LABEL_SPACE - w, y - 3, buf);
            sc_text(out_r + SC_TICK_LEN + SC_LABEL_SPACE, y - 3, buf);
        }
    }


    sc_text(2, SC_HP_Y, "HP");
    sc_rect(SC_HP_X, SC_HP_Y, SC_HP_W, SC_BAR_H, SC_RET);
    sc_text(SC_AWR_X - 20, SC_AWR_Y, "AWR");
    sc_rect(SC_AWR_X, SC_AWR_Y, SC_AWR_W, SC_BAR_H, SC_RET);
    sc_text(SC_ENEMIES_X - 48, SC_ENEMIES_Y, "ENEMIES:");
    sc_text(SC_RANGE_X - 36, SC_RANGE_Y, "RANGE:");
}

void scope_draw_background(void) {
    LCD_FillScreen(SC_BG);
    sc_clx0 = 0; sc_cly0 = 0; sc_clx1 = LCD_WIDTH - 1; sc_cly1 = LCD_HEIGHT - 1;
    sc_draw();
}


void scope_restore(int x, int y, int w, int h) {
    LCD_FillRect(x, y, w, h, SC_BG);
    sc_clx0 = x; sc_cly0 = y; sc_clx1 = x + w - 1; sc_cly1 = y + h - 1;
    sc_draw();
}


static void sc_bar(int x, int y, int w, unsigned char pct, unsigned short color) {
    if (pct > 100){ 
        pct = 100;
    }
    int inner = w - 2;
    int full  = (inner * pct) / 100;
    LCD_FillRect(x + 1, y + 1, full, SC_BAR_H - 2, color);
    LCD_FillRect(x + 1 + full, y + 1, inner - full, SC_BAR_H - 2, SC_EMPTY);
}

void scope_set_hp(unsigned char pct)  { sc_bar(SC_HP_X,  SC_HP_Y,  SC_HP_W,  pct, SC_HP); }
void scope_set_awr(unsigned char pct) { sc_bar(SC_AWR_X, SC_AWR_Y, SC_AWR_W, pct, SC_AWR); }

void scope_set_enemies(unsigned char n) {
    LCD_DrawInt(SC_ENEMIES_X, SC_ENEMIES_Y, n, 2, SC_TEXT, SC_BG);
}


void scope_set_range(int cm) {
    if (cm < 0) {
        cm = 0;
    }
    if (cm > 999){ 
        cm = 999;
    }
    char buf[6];
    unsigned char n = 0;
    if (cm >= 100) {
        buf[n++] = '0' + cm / 100;
    }
    if (cm >= 10) {
        buf[n++] = '0' + (cm / 10) % 10;
    }
    buf[n++] = '0' + cm % 10;
    buf[n++] = 'C';
    buf[n++] = 'M';
    while (n < 5) buf[n++] = ' ';
    buf[5] = 0;
    LCD_DrawString(SC_RANGE_X, SC_RANGE_Y, buf, SC_TEXT, SC_BG);
}



static unsigned char sc_ping_ok(int x, int y) {
    return x - SC_PING_R >= 0 && x + SC_PING_R < LCD_WIDTH &&
           y - SC_PING_R >= SC_PLAY_TOP && y + SC_PING_R <= SC_PLAY_BOT;
}


void scope_draw_ping(int x, int y) {
    if (!sc_ping_ok(x, y)) {
        return;
    }
    LCD_FillRect(x - SC_PING_R, y, 2 * SC_PING_R + 1, 1, SC_PING);
    LCD_FillRect(x, y - SC_PING_R, 1, 2 * SC_PING_R + 1, SC_PING);
    LCD_FillRect(x - 1, y - 1, 3, 3, SC_PING);
}

void scope_erase_ping(int x, int y) {
    if (!sc_ping_ok(x, y)) {
        return;
    }
    scope_restore(x - SC_PING_R, y - SC_PING_R, 2 * SC_PING_R + 1, 2 * SC_PING_R + 1);
}

#endif
