#include "byzance.h"
#include "servo.h"

Serial pc(SERIAL_TX, SERIAL_RX);

// select some pin with PWM (timer)
Servo myservo(X10);

/*
 * Hlavní programová smyčka
 */
void init(){

	/*
	 * nastavím si baud rychlost sériové linky
	 */
    pc.baud(115200);
    pc.printf("Servo test\n");

}


void loop(){

    for(float p=0; p<1.0; p += 0.1) {
        pc.printf("servo=%f\n", p);
        myservo = p;
        wait(0.2);
    }


    Thread::wait(1000);
}
