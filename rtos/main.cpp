#include "mbed.h"
#include "rtos.h"

Serial pc(D1, D0); // tx, rx
DigitalOut led1(LED1);

void sec_thread(void const *args) {
    while (true) {
        pc.printf("sec_thread\n");
        Thread::wait(1000);
    }
}
 
int main() {
    Thread thread(sec_thread);
    
    while (true) {
        led1 = !led1;
        pc.printf("main\n");
        Thread::wait(500);
    }
}
