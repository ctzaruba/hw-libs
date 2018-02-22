#include "byzance.h"

Serial pc(SERIAL_TX, SERIAL_RX); // tx, rx

#define CALC_ITERATIONS 1000000

void init(){   

	pc.baud(115200);

	Timer t;

    pc.printf("calculating pi using %d iterations...\n", CALC_ITERATIONS);

    float x = 0;
	float z = 0;

	float pi = 0;

	t.start();

	// calculate pi using Gregory-Liebniz series
	for(int n = 0; n < CALC_ITERATIONS; n++) {

		z = 1.0 / (2.0 * n + 1.0);

	    if((n % 2) == 1) {
	        z = z * -1.0;
	    }

	    x = (x + z);
	}

	pi = 4.0 * x;

	t.stop();

	// calc should took about 4-5 ms for 1000 iterations

    pc.printf("pi = %f, calc took %d ms\n", pi, t.read_ms());
}
