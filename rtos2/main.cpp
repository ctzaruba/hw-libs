#include "mbed.h"
#include "rtos.h"

DigitalOut led1(LED1);
DigitalOut led2(PA_5);

void sec_thread(void const *args) {
    while (true) {
        led2 = !led2;
        Thread::wait(1000);
    }
}
 
int main() {
    Thread thread(sec_thread);
    
    while (true) {
        led1 = !led1;
        Thread::wait(500);
    }
}
