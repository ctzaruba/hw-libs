#include "byzance.h"
#include "Servo.h"

Serial pc(SERIAL_TX, SERIAL_RX);

// pin must support PWM (timer)
Servo myservo(X10);

void init(){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);
    pc.printf("Servo test\n");

}

void loop(){

	// move servo forward and return to begin
    for(float p=0; p<1.0; p += 0.1) {
        pc.printf("servo value = %f\n", p);
        myservo = p;
        ThisThread::sleep_for(0.2);
    }

    ThisThread::sleep_for(1000);
}
