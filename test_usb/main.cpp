#include "byzance.h"
//#include "USBSerial.h"

//USBSerial serial;

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

void init(){
    pc.baud(115200);

    //serial.printf("I am a virtual serial port: %d\r\n");

}

void loop() {

	Thread::wait(100);
}

