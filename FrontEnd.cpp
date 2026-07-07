#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/gpio.h"
#include "hardware/interp.h"
#include "hardware/pwm.h"
#include "pico/mutex.h"
#include "pico/multicore.h"
#include <string>

#include "st7789_lcd.pio.h"
#include "sprites.h"
#include "sharedVal.h"

#define ScreenWidth 320
#define ScreenHeight 240
#define ImageSize (ScreenWidth * ScreenHeight)
#define LogImageSize 8

#define DIN 11
#define CLK 10
#define CS 14
#define DC 13
#define RST 12
#define BL 15
#define BZZ 5

#define ClkDIV 1.f

int timeTracker = 0;
    
const uint32_t characters[] = {
    0x0E8FE310, //A = 0
    0x1E8FA3E0, //B = 1
    0x0F8420F0, //C = 2
    0x1E8C63E0, //D = 3
    0x1F87E1F0, //E = 4
    0x1F87E100, //F = 5
    0x1F84E3F0, //G = 6
    0x118FE310, //H = 7
    0x1F2109F0, //I = 8
    0x070862E0, //J = 9
    0x11B62D10, //K = 10
    0x108421F0, //L = 11
    0x1BAD6310, //M = 12
    0x11CD6710, //N = 13
    0x0E8C62E0, //O = 14
    0x1E8FA100, //P = 15
    0x0E8C5C10, //Q = 16
    0x1E8FA920, //R = 17
    0x0E8382E0, //S = 18
    0x1F210840, //T = 19
    0x118C62E0, //U = 20
    0x118A9440, //V = 21
    0x118D6BB0, //W = 22
    0x11511310, //X = 23
    0x11510840, //Y = 24
    0x1F1111F0, //Z = 25
    0x046109F0, //1 = 26
    0x0E8991F0, //2 = 27
    0x1E0B83E0, //3 = 28
    0x0657C420, //4 = 29
    0x1F8783E0, //5 = 30
    0x0F87A3E0, //6 = 31
    0x1F111100, //7 = 32
    0x0E8BA2E0, //8 = 33
    0x0E8BC3E0, //9 = 34
    0x0E8C62E0 //10 = 35
};

uint16_t digimonSprites[12][256];
class DigimonStats{
    private:
        std::string name;
        int hunger;
        int strength;
    
    public:
        DigimonStats(std::string n, int h, int s){
            this->name = n;
            this->hunger = h;
            this->strength = s;
        }

        std::string getName(){
            return this->name;
        }

        int getHunger(){
            return this->hunger;
        }

        int getStrength(){
            return this->strength;
        }
};

static const uint8_t st7789INIT[] = {
    1, 20, 0x01,
    1, 10, 0x11,
    2, 2, 0x3a, 0x55,
    2, 0, 0x36, 0x60,
    5, 0, 0x2a, 0x00, 0x00, ScreenWidth >> 8, ScreenWidth & 0xff,
    5, 0, 0x2b, 0x00, 0x00, ScreenHeight >> 8, ScreenHeight & 0xff,
    1, 2, 0x21,
    1, 2, 0x13,
    1, 2, 0x29,
    0
};

static inline void LCDSETDCCS(bool dc, bool cs){
    sleep_us(1);
    gpio_put_masked((1u << DC) | (1u << CS), !!dc << DC | !!cs << CS);
    sleep_us(1);
}
static inline void LCDWriteCMD(PIO pio, uint sm, const uint8_t *cmd, size_t count){
    st7789_lcd_wait_idle(pio, sm);
    LCDSETDCCS(0, 0);
    st7789_lcd_put(pio, sm, *cmd++);
    if(count >= 2){
        st7789_lcd_wait_idle(pio, sm);
        LCDSETDCCS(1, 0);
        for(size_t i = 0; i < count - 1; ++i){
            st7789_lcd_put(pio, sm, *cmd++);
        }
    }
    st7789_lcd_wait_idle(pio, sm);
    LCDSETDCCS(1, 1);
}
static inline void LCDINIT(PIO pio, uint sm, const uint8_t *init_seq){
    const uint8_t *cmd = init_seq;
    while(*cmd){
        LCDWriteCMD(pio, sm, cmd + 2, *cmd);
        sleep_ms(*(cmd+1) * 5);
        cmd += *cmd + 2;
    }
}
static inline void st7789StartPixels(PIO pio, uint sm){
    uint8_t cmd = 0x2c;
    LCDWriteCMD(pio, sm, &cmd, 1);
    LCDSETDCCS(1, 0);
}

void LCDSetWindow(PIO pio, uint sm, uint16_t x, uint16_t y, uint16_t w, uint16_t h){
    uint8_t cmdCSet[] = {
        0x2A,
        x >> 8, x & 0xFF,
        (x + w - 1) >> 8, (x + w - 1) & 0xFF
    };

    uint8_t cmdRSet[] = {
        0x2B,
        y >> 8, y & 0xFF,
        (y + h - 1) >> 8, (y + h - 1) & 0xFF
    };

    LCDWriteCMD(pio, sm, &cmdCSet[0], 5);
    LCDWriteCMD(pio, sm, &cmdRSet[0], 5);

    uint8_t cmd_ramwr = 0x2C;
    LCDWriteCMD(pio, sm, &cmd_ramwr, 1);

    LCDSETDCCS(1, 0);
}
void LCDDrawBlock(PIO pio, uint sm, uint16_t s, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data, int flipped){
    LCDSetWindow(pio, sm, x, y, w * s, h * s);
    for(int sy = 0; sy < h; sy++){
        for(int ry = 0; ry < s; ry++){
            for(int sx = 0; sx < w; sx++){
                uint16_t color;
                if(flipped){
                    color = data[sy * w + (w - sx)];
                }else{
                    color = data[sy * w + sx];
                }

                if(color == 0x07E0){
                    color = 0xFFFF;
                }

                for(int i = 0; i < s; i++){
                    st7789_lcd_put(pio, sm, color >> 8);
                    st7789_lcd_put(pio, sm, color & 0xFF);
                }

            }
        }
    }
    LCDSETDCCS(1, 1);
}
void LCDWipeBlock(PIO pio, uint sm, uint16_t s, uint16_t x, uint16_t y, uint16_t w, uint16_t h){
    LCDSetWindow(pio, sm, x, y, w * s, h * s);
    for(int y = 0; y < (s * h); y++){
        for(int x = 0; x < (s * w); x++){
            uint16_t color = 0xFFFF;
            st7789_lcd_put(pio, sm, color >> 8);
            st7789_lcd_put(pio, sm, color & 0xff);
        }
    }
}

void LCDDrawChar(PIO pio, uint sm, uint16_t s, uint16_t x, uint16_t y, char c){
    LCDSetWindow(pio, sm, x, y, 5 * s, 5 * s);

    uint32_t characterInt;
    switch (c) {
        case 'A': characterInt = characters[0]; break;
        case 'B': characterInt = characters[1]; break;
        case 'C': characterInt = characters[2]; break;
        case 'D': characterInt = characters[3]; break;
        case 'E': characterInt = characters[4]; break;
        case 'F': characterInt = characters[5]; break;
        case 'G': characterInt = characters[6]; break;
        case 'H': characterInt = characters[7]; break;
        case 'I': characterInt = characters[8]; break;
        case 'J': characterInt = characters[9]; break;
        case 'K': characterInt = characters[10]; break;
        case 'L': characterInt = characters[11]; break;
        case 'M': characterInt = characters[12]; break;
        case 'N': characterInt = characters[13]; break;
        case 'O': characterInt = characters[14]; break;
        case 'P': characterInt = characters[15]; break;
        case 'Q': characterInt = characters[16]; break;
        case 'R': characterInt = characters[17]; break;
        case 'S': characterInt = characters[18]; break;
        case 'T': characterInt = characters[19]; break;
        case 'U': characterInt = characters[20]; break;
        case 'V': characterInt = characters[21]; break;
        case 'W': characterInt = characters[22]; break;
        case 'X': characterInt = characters[23]; break;
        case 'Y': characterInt = characters[24]; break;
        case 'Z': characterInt = characters[25]; break;
        case '1': characterInt = characters[26]; break;
        case '2': characterInt = characters[27]; break;
        case '3': characterInt = characters[28]; break;
        case '4': characterInt = characters[29]; break;
        case '5': characterInt = characters[30]; break;
        case '6': characterInt = characters[31]; break;
        case '7': characterInt = characters[32]; break;
        case '8': characterInt = characters[33]; break;
        case '9': characterInt = characters[34]; break;
        case '0': characterInt = characters[35]; break;
        default: characterInt = 0; break;
    }   

    int length = 29;
    for(int n = 0; n < 5; n++){
        uint8_t bits[5];
        for(int i = 0; i < 5; i++){
            bits[i] = (characterInt >> (length - 1)) & 1;
            length--;
        }

        for(int row = 0; row < s; row++){
            for(int j = 0; j < 5; j++){
                uint8_t bit = bits[j];
                int col = 0;
                while(col < s){
                    uint16_t color = bit ? 0x0000 : 0xFFFF;
                    st7789_lcd_put(pio, sm, color >> 8);
                    st7789_lcd_put(pio, sm, color & 0xFF);
                    col++;
                }
            }
        }
    }
    
    LCDSETDCCS(1, 1);
}

void beep(uint freq, uint dur, uint slice){
    uint32_t div = 125000000 / freq;

    pwm_set_wrap(slice, div);
    pwm_set_chan_level(slice, pwm_gpio_to_channel(BZZ), div / 2);

    pwm_set_enabled(slice, true);
    sleep_ms(dur);
    pwm_set_enabled(slice, false);
}

void loadSprites(uint16_t arr[][256], int maxR, int maxC, std::string arrName){
    int row = 0;
    int col = 0;
    for(int spriteIndex = 0; spriteIndex < (maxC * maxR); spriteIndex++){
        for(int i = 0; i < 16; i++){
            for(int j = 0; j < 16; j++){
                if(arrName == "menu"){
                    arr[spriteIndex][i * 16 + j] = menu[((row * 16 + i) * 64) + (col * 16 + j)];
                }else if(arrName == "food"){
                    arr[spriteIndex][i * 16 + j] = foodScreen[((row * 16 + i) * 48) + (col * 16 + j)];
                }else if(arrName == "stats"){
                    arr[spriteIndex][i * 16 + j] = statsSprites[((row * 16 + i) * 32) + (col * 16 + j)];
                }else if(arrName == "poop"){
                    arr[spriteIndex][i * 16 + j] = poopSprites[((row * 16 + i) * 32) + (col * 16 + j)];
                }else if(arrName == "wave"){
                    arr[spriteIndex][i * 16 + j] = waveSprite[((row * 16 + i) * 16) + (col * 16 + j)];
                }
                
            }
        }
        
        col++;
        if(col == maxC){
            row++;
            col = 0;
        }
    }
}

void statsScreen(PIO pio, uint sm, uint slice){
    uint16_t statSprites[4][256];
    loadSprites(statSprites, 2, 2, "stats");

    LCDWipeBlock(pio, sm, 1, 0, 0, ScreenWidth, ScreenHeight);

    uint32_t readStatsInterrupt = spin_lock_blocking(digimonLock);
            DigimonStats digiStats("agumon", digi.getHunger(), digi.getStrength());
    spin_unlock(digimonLock, readStatsInterrupt); 

    LCDDrawBlock(pio, sm, 5, 9, 0, 16, 16, digimonSprites[0], 0);

    
    LCDDrawChar(pio, sm, 3, 28, 84, 'H');
    LCDDrawChar(pio, sm, 3, 46, 84, 'U');
    LCDDrawChar(pio, sm, 3, 64, 84, 'N');
    LCDDrawChar(pio, sm, 3, 82, 84, 'G');
    LCDDrawChar(pio, sm, 3, 100, 84, 'E');
    LCDDrawChar(pio, sm, 3, 118, 84, 'R');

    int posX = 16;
    int posY = 100;
    int count = 1;
    
    while(count <= digiStats.getHunger()){
        LCDDrawBlock(pio, sm, 2, posX, posY, 16, 16, statSprites[3], 0);
        posX += 32;
        count++;
    }

    while(count <= 4){
        LCDDrawBlock(pio, sm, 2, posX, posY, 16, 16, statSprites[2], 0);
        posX += 32;
        count++;
    }

    LCDDrawChar(pio, sm, 3, 12, 138, 'S');
    LCDDrawChar(pio, sm, 3, 30, 138, 'T');
    LCDDrawChar(pio, sm, 3, 48, 138, 'R');
    LCDDrawChar(pio, sm, 3, 66, 138, 'E');
    LCDDrawChar(pio, sm, 3, 84, 138, 'N');
    LCDDrawChar(pio, sm, 3, 102, 138, 'G');
    LCDDrawChar(pio, sm, 3, 120, 138, 'T');
    LCDDrawChar(pio, sm, 3, 138, 138, 'H');

    posY = 154;
    posX = 16;
    count = 1;

    while(count <= digiStats.getStrength()){
        LCDDrawBlock(pio, sm, 2, posX, posY, 16, 16, statSprites[3], 0);
        posX += 32;
        count++;
    }

    while(count <= 4){
        LCDDrawBlock(pio, sm, 2, posX, posY, 16, 16, statSprites[2], 0);
        posX += 32;
        count++;
    }

    LCDDrawChar(pio, sm, 3, 28, 192, 'E');
    LCDDrawChar(pio, sm, 3, 46, 192, 'F');
    LCDDrawChar(pio, sm, 3, 64, 192, 'F');
    LCDDrawChar(pio, sm, 3, 82, 192, 'O');
    LCDDrawChar(pio, sm, 3, 100, 192, 'R');
    LCDDrawChar(pio, sm, 3, 118, 192, 'T');

    posY = 208;
    posX = 16;
    count = 1;
    /*while(count <= digiStats.getStrength()){
        LCDDrawBlock(pio, sm, 2, posX, posY, 16, 16, statSprites[3], 0);
        posX += 32;
        count++;
    }*/

    while(count <= 4){
        LCDDrawBlock(pio, sm, 2, posX, posY, 16, 16, statSprites[2], 0);
        posX += 32;
        count++;
    }

    while(true){
        bool pressed2 = !gpio_get(2);
        if(pressed2){
            beep(3000, 50, slice);
            break;
        }
        sleep_ms(200);
        timeTracker += 200;
    }

}

void feedScreen(PIO pio, uint sm, uint slice){
    uint16_t foodSprites[9][256];
    loadSprites(foodSprites, 3, 3, "food");

    LCDWipeBlock(pio, sm, 1, 0, 0, ScreenWidth, ScreenHeight);

    LCDDrawBlock(pio, sm, 6, 160, 14, 16, 16, foodSprites[1], 0);
    LCDDrawBlock(pio, sm, 6, 160, 130, 16, 16, foodSprites[2], 0);
    LCDDrawBlock(pio, sm, 6, 64, 14, 16, 16, foodSprites[0], 0);

    int selection = 0;
    sleep_ms(100);
    while(true){
        bool pressed1 = !gpio_get(4);
        bool pressed2 = !gpio_get(2);
        bool pressed3 = !gpio_get(3);

        if(pressed2){
            beep(3000, 50, slice);
            break;
        }else if(pressed1){
            beep(3000, 50, slice);
            if(selection == 0){
                LCDWipeBlock(pio, sm, 6, 64, 14, 16, 16);
                LCDDrawBlock(pio, sm, 6, 64, 130, 16, 16, foodSprites[0], 0);
                selection = 1;
            }else{
                LCDWipeBlock(pio, sm, 6, 64, 130, 16, 16);
                LCDDrawBlock(pio, sm, 6, 64, 14, 16, 16, foodSprites[0], 0);
                selection = 0;
            }
        }else if(pressed3){
            beep(2000, 50, slice);
            switch(selection){
                case 0:
                    multicore_fifo_push_blocking(1);
                    break;
                case 1:
                    multicore_fifo_push_blocking(2);
                    break;
            }
            break;
        }
        
        sleep_ms(200);
        timeTracker += 200;
    }

}

void waveScreen(PIO pio, uint sm, uint slice){
    uint16_t waveS[1][256];
    loadSprites(waveS, 1, 1, "wave");
    for(int i = 224; i > 0; i -= 30){
        LCDDrawBlock(pio, sm, 6, i, 80, 16, 16, waveS[0], 0);
        sleep_ms(80);
    }
    poopCounter = 0;
}

void displaySelection(PIO pio, uint sm, int s, int selection, int prev, uint16_t menuSprites[16][256]){
    if(prev >= 0){
        LCDDrawBlock(pio, sm, s, (16 + (80 * (prev % 4))), (prev < 4 ? 0 : 192), 16, 16, menuSprites[prev], 0);
    }
    if(selection >= 0){
        LCDDrawBlock(pio, sm, s, (16 + (80 * (selection % 4))), (selection < 4 ? 0 : 192), 16, 16, menuSprites[selection + 8], 0);
    }
}
void menuScreen(PIO pio, uint sm, uint slice){
    uint16_t menuSprites[16][256];
    uint16_t poops[2][256];
    loadSprites(menuSprites, 4, 4, "menu");
    loadSprites(poops, 1, 2, "poop");

    LCDDrawBlock(pio, sm, 3, 16, 0, 16, 16, menuSprites[0], 0);
    LCDDrawBlock(pio, sm, 3, 96, 0, 16, 16, menuSprites[1], 0);
    LCDDrawBlock(pio, sm, 3, 176, 0, 16, 16, menuSprites[2], 0);
    LCDDrawBlock(pio, sm, 3, 256, 0, 16, 16, menuSprites[3], 0);
    LCDDrawBlock(pio, sm, 3, 16, 192, 16, 16, menuSprites[4], 0);
    LCDDrawBlock(pio, sm, 3, 96, 192, 16, 16, menuSprites[5], 0);
    LCDDrawBlock(pio, sm, 3, 176, 192, 16, 16, menuSprites[6], 0);
    LCDDrawBlock(pio, sm, 3, 256, 192, 16, 16, menuSprites[7], 0);
    LCDDrawBlock(pio, sm, 6, 120, 80, 16, 16, digimonSprites[0], 0);
    int digimonX = 120;
    int flipper = 0;
    int digiSprite = 0;
    int poopSprite = 0;

    int selection = -1;
    int prev;

    while(true){
        bool pressed1 = !gpio_get(2); //white
        bool pressed2 = !gpio_get(4);
        bool pressed3 = !gpio_get(3); //purple

        if(pressed1 && !pressed2){
            prev = selection;
            selection++;
            if(selection == 7){
                selection = -1;
            }
            beep(3000, 50, slice);
            displaySelection(pio, sm, 3, selection, prev, menuSprites);
        }else if(!pressed1 && pressed2){
            prev = selection;
            selection--;
            if(selection == -2){
                selection = 6;
            }
            beep(3000, 50, slice);
            displaySelection(pio, sm, 3, selection, prev, menuSprites);
        }else if(pressed3 && selection >= 0){
            beep(2000, 50, slice);
            switch(selection){
                case 0:
                    statsScreen(pio, sm, slice);
                    break;
                case 1:
                    feedScreen(pio, sm, slice);
                    break;
                case 4:
                    waveScreen(pio, sm, slice);
                    break;
            }
            LCDWipeBlock(pio, sm, 1, 0, 0, ScreenWidth, ScreenHeight);

            LCDDrawBlock(pio, sm, 3, 16, 0, 16, 16, menuSprites[0], 0);
            LCDDrawBlock(pio, sm, 3, 96, 0, 16, 16, menuSprites[1], 0);
            LCDDrawBlock(pio, sm, 3, 176, 0, 16, 16, menuSprites[2], 0);
            LCDDrawBlock(pio, sm, 3, 256, 0, 16, 16, menuSprites[3], 0);
            LCDDrawBlock(pio, sm, 3, 16, 192, 16, 16, menuSprites[4], 0);
            LCDDrawBlock(pio, sm, 3, 96, 192, 16, 16, menuSprites[5], 0);
            LCDDrawBlock(pio, sm, 3, 176, 192, 16, 16, menuSprites[6], 0);
            LCDDrawBlock(pio, sm, 3, 256, 192, 16, 16, menuSprites[7], 0);
            LCDDrawBlock(pio, sm, 6, digimonX, 80, 16, 16, digimonSprites[0], flipper);
            displaySelection(pio, sm, 3, selection, prev, menuSprites);
        }

        if(timeTracker >= 1000){
            int curr = digimonX;
            if(digimonX < 54){
                flipper = 1;
            }else if(digimonX > 170){
                flipper = 0;
            }

            if(flipper == 0){
                digimonX -= 6;
            }else if(flipper == 1){
                digimonX += 6;
            }

            for(int p = 0; p < poopCounter; p++){
                LCDWipeBlock(pio, sm, 3, (p / 2 * 272), 128 - (48 * (p % 2)), 16, 16);
                LCDDrawBlock(pio, sm, 3, (p / 2 * 272), 128 - (48 * (p % 2)), 16, 16, poops[poopSprite % 2], 0);
            }
            LCDWipeBlock(pio, sm, 6, curr, 80, 16, 16);
            LCDDrawBlock(pio, sm, 6, digimonX, 80, 16, 16, digimonSprites[digiSprite % 2], flipper);
            timeTracker = 0;
            poopSprite++;
            digiSprite++;

            if(digiSprite == 10000001){
                digiSprite = 0;
                poopSprite = 0;
            }

        }


        sleep_ms(200);
        timeTracker += 200;
    }
}


int front_end_main(){
    stdio_init_all();

    PIO pio = pio0;
    uint sm = 0;
    uint offset = pio_add_program(pio, &st7789_lcd_program);
    st7789_lcd_program_init(pio, sm, offset, DIN, CLK, ClkDIV);

    gpio_init(CS);
    gpio_init(DC);
    gpio_init(RST);
    gpio_init(BL);
    gpio_set_dir(CS, GPIO_OUT);
    gpio_set_dir(DC, GPIO_OUT);
    gpio_set_dir(RST, GPIO_OUT);
    gpio_set_dir(BL, GPIO_OUT);

    gpio_put(CS, 1);
    gpio_put(RST, 1);
    LCDINIT(pio, sm, st7789INIT);
    gpio_put(BL, 1);

    gpio_init(2);
    gpio_set_dir(2, GPIO_IN);
    gpio_pull_up(2);

    gpio_init(3);
    gpio_set_dir(3, GPIO_IN);
    gpio_pull_up(3);

    gpio_init(4);
    gpio_set_dir(4, GPIO_IN);
    gpio_pull_up(4);

    gpio_init(BZZ);
    gpio_set_dir(BZZ, GPIO_OUT);
    gpio_set_function(BZZ, GPIO_FUNC_PWM);
    uint slice = pwm_gpio_to_slice_num(BZZ);

    st7789StartPixels(pio, sm);

    int row = 0;
    int col = 0;
    for(int spriteIndex = 0; spriteIndex < 12; spriteIndex++){
        for(int i = 0; i < 16; i++){
            for(int j = 0; j < 16; j++){
                digimonSprites[spriteIndex][i * 16 + j] = agumon[((row * 16 + i) * 48) + (col * 16 + j)];
                
            }
        }
        
        col++;
        if(col == 3){
            row++;
            col = 0;
        }
    }

    for(int y = 0; y < ScreenHeight; y++){
        for(int x = 0; x < ScreenWidth; x++){
            uint16_t color = 0xFFFF;
            st7789_lcd_put(pio, sm, color >> 8);
            st7789_lcd_put(pio, sm, color & 0xff);
        }
    }
    
    menuScreen(pio, sm, slice);

        
}
