#include "byzance.h"

USBSerial	usb(0x1f00, 0x2012, 0x0001, false);

DIGITAL_INPUT(demo_input, {
    usb.printf("demo_input: %d \n", value);
})

void init(){

	usb.printf("Hello world from YODAG3E\n");
}

void loop(){

	usb.printf("ip=%s\n", Byzance::get_ip_address());
	Thread::wait(1000);
}



