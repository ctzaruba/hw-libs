#include "mbed.h"

Serial pc(USBTX, USBRX); // tx, rx


int main(int argc, char* argv[])
{   
    pc.printf("Start\n\r");

    float version = 0.5;

    pc.printf("FLOAT TEST is %f\n", version);
    return 0;
}
