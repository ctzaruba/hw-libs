#include "mbed.h"
#include "inc_blink.h"
 
Serial pc(PA_9, PA_10); // tx, rx
Blink b;
 
int main() {
    pc.printf("Hello World!\n");
    b.start();
}
