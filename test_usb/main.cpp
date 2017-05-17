#include "byzance.h"
#include "USBSerial.h"

//USBSerial serial;
USBSerial serial(0x1f00, 0x2012, 0x0001, true);

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

void init(){

    pc.baud(115200);

    serial.printf("I am a virtual serial port\r\n");

}

void loop() {

	pc.printf("Program running\n");

	serial.printf("I am a virtual serial port running\r\n");

	Thread::wait(100);
}

