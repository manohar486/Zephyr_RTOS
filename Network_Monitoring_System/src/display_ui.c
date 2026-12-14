#include "display_ui.h"
#include "ili9341.h"
#include "spi1_custom.h"
#include <zephyr/kernel.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

static const uint8_t font[36][5]={
{0x3e,0x51,0x49,0x45,0x3e},{0x00,0x42,0x7f,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},
{0x27,0x45,0x45,0x45,0x39},{0x3c,0x4a,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},{0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1e},
{0x7e,0x11,0x11,0x11,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},
{0x7f,0x09,0x09,0x09,0x01},{0x3e,0x41,0x49,0x49,0x7a},{0x7f,0x08,0x08,0x08,0x7f},{0x00,0x41,0x7f,0x41,0x00},{0x7f,0x40,0x40,0x40,0x40},
{0x7f,0x08,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},{0x7f,0x02,0x0c,0x02,0x7f},{0x7f,0x04,0x08,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},
{0x7f,0x09,0x09,0x09,0x06},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7f,0x01,0x01},
{0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},{0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,0x08,0x14,0x63},{0x07,0x08,0x70,0x08,0x07},
{0x61,0x51,0x49,0x45,0x43}
};
static const uint8_t blank[5]={0};
static const uint8_t *glyph(char c)
{
    if(c>='0'&&c<='9')return font[(unsigned)(c-'0')];
    if(c>='A'&&c<='Z')return font[10U+(unsigned)(c-'A')];
    if(c=='.'){static const uint8_t d[5]={0,0x60,0x60,0,0};return d;}
    if(c==':'){static const uint8_t d[5]={0,0x36,0x36,0,0};return d;}
    if(c=='-'){static const uint8_t d[5]={8,8,8,8,8};return d;}
    return blank;
}
static int command(uint8_t c){return spi1_custom_write(false,&c,1U);}
static int data(const uint8_t *p,size_t n){return spi1_custom_write(true,p,n);}
static int window(uint16_t x,uint16_t y,uint16_t w,uint16_t h)
{
    uint8_t b[4];int r=command(0x2a);if(r)return r;b[0]=x>>8;b[1]=x;b[2]=(x+w-1U)>>8;b[3]=x+w-1U;r=data(b,4);if(r)return r;
    r=command(0x2b);if(r)return r;b[0]=y>>8;b[1]=y;b[2]=(y+h-1U)>>8;b[3]=y+h-1U;r=data(b,4);if(r)return r;return command(0x2c);
}
static int fill(uint16_t color)
{
    uint8_t row[ILI9341_WIDTH*2U];for(unsigned i=0;i<ILI9341_WIDTH;i++){row[2*i]=color>>8;row[2*i+1]=color;}
    int r=window(0,0,ILI9341_WIDTH,ILI9341_HEIGHT);if(r)return r;
    for(unsigned y=0;y<ILI9341_HEIGHT;y++){r=data(row,sizeof(row));if(r)return r;}return 0;
}
static int draw_char(char c, uint16_t x, uint16_t y,
                     uint16_t fg, uint16_t bg)
{
    const uint8_t *g = glyph(c);

    if (((uint32_t)x + 10U > ILI9341_WIDTH) ||
        ((uint32_t)y + 14U > ILI9341_HEIGHT)) {
        return -EINVAL;
    }

    for (unsigned int py = 0U; py < 14U; ++py) {
        unsigned int gy = py / 2U;
        uint8_t rgb[20];

        for (unsigned int px = 0U; px < 10U; ++px) {
            uint16_t color = (g[px / 2U] & (1U << gy)) ? fg : bg;
            rgb[2U * px] = (uint8_t)(color >> 8);
            rgb[(2U * px) + 1U] = (uint8_t)color;
        }

        int ret = window(x, (uint16_t)(y + py), 10U, 1U);
        if (ret != 0) {
            return ret;
        }

        ret = data(rgb, sizeof(rgb));
        if (ret != 0) {
            return ret;
        }
    }

    return 0;
}

static int draw_text(const char *text, uint16_t x, uint16_t y,
                     uint16_t fg, uint16_t bg)
{
    if (text == NULL) {
        return -EINVAL;
    }

    while (*text != '\0') {
        int ret = draw_char(*text, x, y, fg, bg);
        if (ret != 0) {
            return ret;
        }

        x = (uint16_t)(x + 12U);
        ++text;
    }

    return 0;
}
int display_ui_init(void)
{
    int ret = spi1_custom_init();

    if (ret != 0) {
        return ret;
    }

    return ili9341_init();
}

int display_ui_render(const display_message_t *message)
{
    int ret;
    const char *title;

    if (message == NULL) {
        return -EINVAL;
    }

    ret = fill(ILI9341_BLACK);
    if (ret != 0) {
        return ret;
    }

    switch (message->mode) {
    case DISPLAY_LED:
        title = "LED STATUS";
        break;
    case DISPLAY_TEMP:
        title = "TEMP STATUS";
        break;
    case DISPLAY_COMPLETE:
        title = "COMPLETE";
        break;
    default:
        return -EINVAL;
    }

    ret = draw_text(title, 12U, 18U, ILI9341_CYAN, ILI9341_BLACK);
    if (ret != 0) {
        return ret;
    }

    if ((message->mode == DISPLAY_LED) ||
        (message->mode == DISPLAY_COMPLETE)) {
        ret = draw_text(message->led13 ? "LED13 ON" : "LED13 OFF",
                        12U, 80U,
                        message->led13 ? ILI9341_GREEN : ILI9341_RED,
                        ILI9341_BLACK);
        if (ret != 0) {
            return ret;
        }

        ret = draw_text(message->led14 ? "LED14 ON" : "LED14 OFF",
                        12U, 120U,
                        message->led14 ? ILI9341_GREEN : ILI9341_RED,
                        ILI9341_BLACK);
        if (ret != 0) {
            return ret;
        }
    }

    if ((message->mode == DISPLAY_TEMP) ||
        (message->mode == DISPLAY_COMPLETE)) {
        char text[32];
        uint16_t temp_y = (message->mode == DISPLAY_COMPLETE) ? 180U : 90U;
        uint16_t adc_y = (message->mode == DISPLAY_COMPLETE) ? 220U : 130U;

        (void)snprintf(text, sizeof(text), "TEMP %d.%02d C",
                       (int)(message->temp_centi_c / 100),
                       (int)(message->temp_centi_c % 100));

        ret = draw_text(text, 12U, temp_y,
                        ILI9341_YELLOW, ILI9341_BLACK);
        if (ret != 0) {
            return ret;
        }

        (void)snprintf(text, sizeof(text), "ADC %u",
                       (unsigned int)message->adc_raw);

        ret = draw_text(text, 12U, adc_y,
                        ILI9341_WHITE, ILI9341_BLACK);
        if (ret != 0) {
            return ret;
        }
    }

    return 0;
}
