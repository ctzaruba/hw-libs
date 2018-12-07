#include "byzance.h"
#include "USBSerial.h"

USBSerial usb(0x1f00, 0x2012, 0x0001, true);

void loop() {

	usb.printf("I am a virtual serial port running\n");

	ThisThread::sleep_for(100);
}

