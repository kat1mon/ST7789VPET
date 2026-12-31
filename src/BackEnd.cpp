#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "sharedVal.h"

extern void front_end_main();

spin_lock_t *digimonLock;
spin_lock_t *timeLock;
Digimon digi(0, 0, 0, 0, 0, 0, 0, 0, 0);
int64_t seconds;
int poopCounter;


int main(){
    stdio_init_all();
    digimonLock = spin_lock_instance(0);
    timeLock = spin_lock_instance(1);
    int64_t start = to_us_since_boot(get_absolute_time()) / 1000000;
    int64_t lastPoop = to_us_since_boot(get_absolute_time()) / 1000000;;
    
    multicore_launch_core1(front_end_main);

    while(true){
        uint32_t interrupts = spin_lock_blocking(timeLock);
            seconds = to_us_since_boot(get_absolute_time()) / 1000000;
        spin_unlock(timeLock, interrupts); 
        
        if(multicore_fifo_rvalid()){
            uint32_t cmd = multicore_fifo_pop_blocking();
            int curr;
            switch(cmd){
                case 1:{
                    uint32_t feedingInterrupt = spin_lock_blocking(digimonLock);
                       curr = digi.getHunger();
                        if(curr < 4){
                            digi.setHunger(++curr);
                        }
                    spin_unlock(digimonLock, feedingInterrupt); 
                    break;
                }
                
                case 2:{
                    uint32_t pillInterrupt = spin_lock_blocking(digimonLock);
                        curr = digi.getStrength();
                        if(curr < 4){
                            digi.setStrength(++curr);
                        }
                    spin_unlock(digimonLock, pillInterrupt);
                    break;
                }
            }
        }

        if((seconds - lastPoop) == 60){
            uint32_t poopInterrupt = spin_lock_blocking(digimonLock);
                int curr = digi.getHunger();
                if(curr > 0){
                    digi.setHunger(--curr);
                    if(poopCounter < 4){
                        poopCounter++;
                    }
                }
            spin_unlock(digimonLock, poopInterrupt);
            lastPoop = to_us_since_boot(get_absolute_time()) / 1000000;
        }

        sleep_ms(5);
    }
}