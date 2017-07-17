#include "byzance.h"

DigitalOut led(X05);
Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

void init(){
    pc.printf("Hello world\n");
}

void loop(){
    pc.printf("Test\n");
    led = !led;
    pc.printf("mac=%s\n", Byzance::get_mac());
    pc.printf("ip=%s\n", Byzance::get_ip());
    Thread::wait(1000);
}
