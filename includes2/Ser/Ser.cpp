#include "mbed.h"
#include "Ser.h"

Serial pc(USBTX, USBRX); // tx, rx
 
void Ser::write() {
    pc.printf("Serial World!\n");
}
