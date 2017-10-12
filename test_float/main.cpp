#include "byzance.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

void init(){   
    pc.printf("Start\n\r");

    float version = 0.5;

    pc.printf("FLOAT TEST is %f\n", version);
}
