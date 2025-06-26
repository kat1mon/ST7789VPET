#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "sharedVal.h"

extern void front_end_main();

spin_lock_t *digimonLock;
spin_lock_t *timeLock;
Digimon digi(0, 0, 0, 0, 0, 0, 0, 0, 0);
int64_t seconds;

int main(){
    stdio_init_all();
    digimonLock = spin_lock_instance(0);
    timeLock = spin_lock_instance(1);
    int64_t start = to_us_since_boot(get_absolute_time()) / 1000000;
    
    multicore_launch_core1(front_end_main);

    while(true){
        uint32_t interrupts = spin_lock_blocking(timeLock);
            seconds = to_us_since_boot(get_absolute_time()) / 1000000;
        spin_unlock(timeLock, interrupts); 
        
        if(multicore_fifo_rvalid()){
            uint32_t cmd = multicore_fifo_pop_blocking();
            switch(cmd){
                case 1:
                    uint32_t feedingInterrupt = spin_lock_blocking(digimonLock);
                        int curr = digi.getHunger();
                        if(curr < 4){
                            digi.setHunger(++curr);
                        };
                    spin_unlock(digimonLock, feedingInterrupt); 
                    break;
            }
        }

        sleep_ms(10);
    }
}