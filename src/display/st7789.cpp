#include "st7789.h"

#include "pico/stdlib.h"
#include "st7789_lcd.pio.h"

static const uint32_t characters[] = {
    0x0E8FE310, 0x1E8FA3E0, 0x0F8420F0, 0x1E8C63E0, 0x1F87E1F0,
    0x1F87E100, 0x1F84E3F0, 0x118FE310, 0x1F2109F0, 0x070862E0,
    0x11B62D10, 0x108421F0, 0x1BAD6310, 0x11CD6710, 0x0E8C62E0,
    0x1E8FA100, 0x0E8C5C10, 0x1E8FA920, 0x0E8382E0, 0x1F210840,
    0x118C62E0, 0x118A9440, 0x118D6BB0, 0x11511310, 0x11510840,
    0x1F1111F0, 0x046109F0, 0x0E8991F0, 0x1E0B83E0, 0x0657C420,
    0x1F8783E0, 0x0F87A3E0, 0x1F111100, 0x0E8BA2E0, 0x0E8BC3E0,
    0x0E8C62E0
};

static inline void LCDSETDCCS(bool dc, bool cs) {
    sleep_us(1);
    gpio_put_masked(
        (1u << ST7789_DC_PIN) | (1u << ST7789_CS_PIN),
        !!dc << ST7789_DC_PIN | !!cs << ST7789_CS_PIN
    );
    sleep_us(1);
}

void LCDWriteCMD(PIO pio, uint sm, const uint8_t *cmd, size_t count) {
    st7789_lcd_wait_idle(pio, sm);
    LCDSETDCCS(false, false);
    st7789_lcd_put(pio, sm, *cmd++);
    if (count >= 2) {
        st7789_lcd_wait_idle(pio, sm);
        LCDSETDCCS(true, false);
        for (size_t i = 0; i < count - 1; ++i) {
            st7789_lcd_put(pio, sm, *cmd++);
        }
    }
    st7789_lcd_wait_idle(pio, sm);
    LCDSETDCCS(true, true);
}

void LCDINIT(PIO pio, uint sm, const uint8_t *init_seq) {
    const uint8_t *cmd = init_seq;
    while (*cmd) {
        LCDWriteCMD(pio, sm, cmd + 2, *cmd);
        sleep_ms(*(cmd + 1) * 5);
        cmd += *cmd + 2;
    }
}

void st7789StartPixels(PIO pio, uint sm) {
    uint8_t cmd = 0x2C;
    LCDWriteCMD(pio, sm, &cmd, 1);
    LCDSETDCCS(true, false);
}

void LCDSetWindow(PIO pio, uint sm, uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    uint8_t cmdCSet[] = {
        0x2A,
        static_cast<uint8_t>(x >> 8), static_cast<uint8_t>(x & 0xFF),
        static_cast<uint8_t>((x + w - 1) >> 8), static_cast<uint8_t>((x + w - 1) & 0xFF)
    };
    uint8_t cmdRSet[] = {
        0x2B,
        static_cast<uint8_t>(y >> 8), static_cast<uint8_t>(y & 0xFF),
        static_cast<uint8_t>((y + h - 1) >> 8), static_cast<uint8_t>((y + h - 1) & 0xFF)
    };

    LCDWriteCMD(pio, sm, cmdCSet, 5);
    LCDWriteCMD(pio, sm, cmdRSet, 5);

    uint8_t cmd_ramwr = 0x2C;
    LCDWriteCMD(pio, sm, &cmd_ramwr, 1);
    LCDSETDCCS(true, false);
}

void LCDDrawBlock(PIO pio, uint sm, uint16_t s, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data, int flipped) {
    LCDSetWindow(pio, sm, x, y, w * s, h * s);
    for (int sy = 0; sy < h; ++sy) {
        for (int ry = 0; ry < s; ++ry) {
            for (int sx = 0; sx < w; ++sx) {
                uint16_t color = flipped
                    ? data[sy * w + (w - 1 - sx)]
                    : data[sy * w + sx];
                if (color == 0x07E0) {
                    color = 0xFFFF;
                }
                for (int i = 0; i < s; ++i) {
                    st7789_lcd_put(pio, sm, color >> 8);
                    st7789_lcd_put(pio, sm, color & 0xFF);
                }
            }
        }
    }
    LCDSETDCCS(true, true);
}

void LCDWipeBlock(PIO pio, uint sm, uint16_t s, uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    LCDSetWindow(pio, sm, x, y, w * s, h * s);
    for (int py = 0; py < s * h; ++py) {
        for (int px = 0; px < s * w; ++px) {
            st7789_lcd_put(pio, sm, 0xFF);
            st7789_lcd_put(pio, sm, 0xFF);
        }
    }
    LCDSETDCCS(true, true);
}

void LCDDrawChar(PIO pio, uint sm, uint16_t s, uint16_t x, uint16_t y, char c) {
    LCDSetWindow(pio, sm, x, y, 5 * s, 5 * s);

    uint32_t characterInt = 0;
    if (c >= 'A' && c <= 'Z') {
        characterInt = characters[c - 'A'];
    } else if (c >= '1' && c <= '9') {
        characterInt = characters[c - '1' + 26];
    } else if (c == '0') {
        characterInt = characters[35];
    }

    int length = 29;
    for (int n = 0; n < 5; ++n) {
        uint8_t bits[5];
        for (int i = 0; i < 5; ++i) {
            bits[i] = (characterInt >> (length - 1)) & 1;
            --length;
        }

        for (int row = 0; row < s; ++row) {
            for (int j = 0; j < 5; ++j) {
                uint16_t color = bits[j] ? 0x0000 : 0xFFFF;
                for (int col = 0; col < s; ++col) {
                    st7789_lcd_put(pio, sm, color >> 8);
                    st7789_lcd_put(pio, sm, color & 0xFF);
                }
            }
        }
    }

    LCDSETDCCS(true, true);
}