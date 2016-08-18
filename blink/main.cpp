#include "mbed.h"

DigitalOut ledGreen(LED_GREEN);
DigitalOut ledRed(LED_RED);
DigitalOut ledSys(LED_SYS);

DigitalOut ledX00(X00);

Serial pc(SERIAL_TX, SERIAL_RX);

int main() {
    uint8_t i = 0;
    while(1) {
        ledGreen = (i % 3) == 0;
        ledRed = (i % 3) == 1;
        ledSys = (i % 3) == 2;

        ledX00 = (i % 2) == 0;

        i++;
        wait_ms(200);
    }
}
