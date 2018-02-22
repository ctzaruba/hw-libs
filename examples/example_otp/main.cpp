#include "mbed.h"
//#ifdef 0
#include "byzance.h"
//#endif

#include "otp.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

void writeMacAddress() {

    OTP::write(0, 0, 0xBE);
    OTP::write(0, 1, 0xFF);
    OTP::write(0, 2, 0xFF);
    OTP::write(0, 3, 0xFF);
    OTP::write(0, 4, 0xFF);
    OTP::write(0, 5, 0xFF);

    pc.printf("Mac written: %02x:%02x:%02x:%02x:%02x:%02x\n\r", OTP::read(0, 0), OTP::read(0, 1), OTP::read(0, 2), OTP::read(0, 3), OTP::read(0, 4), OTP::read(0, 5));
}

void init(){
    pc.baud(115200);
    //writeMacAddress(); // TODO: think about it!!!
}



void loop(){

	pc.printf("Mac: %02x:%02x:%02x:%02x:%02x:%02x\n\r", OTP::read(0, 0), OTP::read(0, 1), OTP::read(0, 2), OTP::read(0, 3), OTP::read(0, 4), OTP::read(0, 5));

	wait_ms(1000);

}
