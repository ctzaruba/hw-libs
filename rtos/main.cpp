#include "mbed.h"
#include "rtos.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

DigitalOut ledSys(LED_SYS);
DigitalOut ledRed(LED_RED);
DigitalOut ledGrn(LED_GRN);

void sec_thread(void const *args) {
    while (true) {
        ledRed = !ledRed;
        pc.printf("sec_thread\n");
        Thread::wait(1000);
    }
}

void third_thread(void const *args) {
    while (true) {
        ledGrn = !ledGrn;
        pc.printf("third_thread\n");
        Thread::wait(2000);
    }
}
 
int main() {
    pc.baud(115200);
    Thread thread1(sec_thread);
    Thread thread2(third_thread);
    
    while (true) {
        ledSys = !ledSys;
        pc.printf("main\n");
        Thread::wait(500);
    }
}
