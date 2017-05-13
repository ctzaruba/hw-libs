#include "mbed.h"
//#ifdef 0
#include "byzance.h"
//#endif

#include "otp.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

int offset = 0;

void writeMacAddress() {

    OTP::write(0, offset+0, 0xBE);
    OTP::write(0, offset+1, 0xFF);
    OTP::write(0, offset+2, 0xFF);
    OTP::write(0, offset+3, 0xFF);
    OTP::write(0, offset+4, 0xFF);
    OTP::write(0, offset+5, 0xFF);

    pc.printf("Mac writed: %02x:%02x:%02x:%02x:%02x:%02x\n\r", OTP::read(0, offset+0), OTP::read(0, offset+1), OTP::read(0, offset+2), OTP::read(0, offset+3), OTP::read(0, offset+4), OTP::read(0, offset+5));
}

void init(){
    pc.baud(115200);
    //writeMacAddress(); // TODO: think about it!!!
}



void loop(){

	pc.printf("Mac: %02x:%02x:%02x:%02x:%02x:%02x\n\r", OTP::read(0, offset+0), OTP::read(0, offset+1), OTP::read(0, offset+2), OTP::read(0, offset+3), OTP::read(0, offset+4), OTP::read(0, offset+5));

	wait_ms(1000);

}
