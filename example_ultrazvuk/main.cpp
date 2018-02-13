#include "byzance.h"

/*
 * Test_ultrazvuk
 * napajeni MUSI byt +5V0, na +3V3 to nefunguje
 */

// seriovka
Serial pc(SERIAL_TX, SERIAL_RX);

// ultrazvuk TRIG na X06
DigitalOut trig(X02);

// ultrazvuk ECHO na X04 (jsou tam pripadne i timery T3CH3, T1CH2N)
DigitalIn echo(X03);

// timer
Timer timer;

DigitalOut ledRed(X00);
DigitalOut ledGrn(X01);

// vzdalenost v cm
int distance_cm;

bool measuring = 0;

int getDistance(void);

/*
 * Ioda -> Blocko
 */
ANALOG_OUTPUT(ultrasonic_data_cm);

/*
 * Blocko -> Ioda
 */
DIGITAL_INPUT(led_red, {
    ledRed = value;
    pc.printf("led_green: %d \n", value);
})

/*
 * Blocko -> Ioda
 */
DIGITAL_INPUT(led_grn, {
    ledGrn = value;
    pc.printf("led_red: %d \n", value);
})


void init(){
	pc.baud(115200);
	timer.start();
	pc.printf("Ultrazvuk demo\n");
}

void loop() {

	distance_cm = getDistance();

	if(distance_cm > 400 || distance_cm < 1){
		pc.printf("Out of range\n");
	} else {
		pc.printf("Distance = %d cm\n", distance_cm);
		ultrasonic_data_cm(distance_cm);
	}

	Thread::wait(1000);
}


/**
 * Vysle 10us pulz na TRIG a meri sirku pulzu vracenou na ECHO
 * @param	none
 * @return	prepocitana vzdalenost v cm
 *
 */
int getDistance(void){

	// 10 microsecond pulse
	trig = 1;
	wait_us(10);
	trig = 0;

	// reset timer
	timer.reset();

    while(!echo){
    	// waiting too long for rising edge
    	if(timer.read_ms()>100) return 0;
    }

	// reset timer
	timer.reset();

    while(echo){
    	// waiting too long for falling edge
    	if(timer.read_ms()>100) return 0;
    }
    //timer.stop();

    return timer.read_us()/58;  			// prepocet na vzdalenost v cm
}
