#ifndef ST7789_H
#define ST7789_H

#include <stddef.h>
#include <stdint.h>

#include "hardware/pio.h"

#define ST7789_CS_PIN 14
#define ST7789_DC_PIN 13

void LCDWriteCMD(PIO pio, uint sm, const uint8_t *cmd, size_t count);
void LCDINIT(PIO pio, uint sm, const uint8_t *init_seq);
void LCDSetWindow(PIO pio, uint sm, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void LCDDrawBlock(PIO pio, uint sm, uint16_t s, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data, int flipped);
void LCDWipeBlock(PIO pio, uint sm, uint16_t s, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void LCDDrawChar(PIO pio, uint sm, uint16_t s, uint16_t x, uint16_t y, char c);
void st7789StartPixels(PIO pio, uint sm);

#endif