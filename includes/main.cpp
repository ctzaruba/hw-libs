#include "mbed.h"
#include "inc_blink.h"
 
Serial pc(D1, D0); // tx, rx
Blink b;
 
int main() {
    pc.printf("Hello World!\n");
    b.start();
}
