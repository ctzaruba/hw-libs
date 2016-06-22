#include "mbed.h"
#include "rtos.h"

#if defined(TARGET_BYZANCE_YODAG2)
Serial pc(PB_6, PB_7); // tx, rx
DigitalOut led1(PE_6);
#endif
#if defined(TARGET_BYZANCE_WRLSKITG2)
Serial pc(PA_9, PA_10); // tx, rx
DigitalOut led1(PB_5);
#endif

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
