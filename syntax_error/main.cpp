#include "mbed.h"
 
Serial pc(D1A, D0); // tx, rx
DigitalOut myled(LED1);
 
int main() {
    pc.printf("Hello World!\n");
    while(1) {
        myled = 1;
        waitw(0.2);
        myled = 0;
        wait(0.2);
        pc.printf("Test!\n");
    }
}
