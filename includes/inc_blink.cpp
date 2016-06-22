#include "mbed.h"
#include "inc_blink.h"

DigitalOut myled(PB_5);
 
void Blink::start() {
    while(1) {
        myled = 1;
        wait(0.1);
        myled = 0;
        wait(0.1);
    }
}
