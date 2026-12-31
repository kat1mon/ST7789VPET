#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/gpio.h"
#include "hardware/interp.h"
#include "hardware/pwm.h"
#include "pico/mutex.h"
#include "pico/multicore.h"
#include <string>

#include "st7789_lcd.pio.h"
#include "display/st7789.h"
#include "sprites.h"
#include "sharedVal.h"

#define ScreenWidth 320
#define ScreenHeight 240
#define ImageSize (ScreenWidth * ScreenHeight)
#define LogImageSize 8

#define DIN 11
#define CLK 10
#define CS ST7789_CS_PIN
#define DC ST7789_DC_PIN
#define RST 12
#define BL 15
#define BZZ 5

#define ClkDIV 1.f

int timeTracker = 0;
    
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
