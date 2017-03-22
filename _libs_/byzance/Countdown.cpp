#include "Countdown.h"

Countdown::Countdown(void){
    t = Timer();   
}

Countdown::Countdown(int ms) {
    t = Timer();
    countdown_ms(ms);   
}

bool Countdown::expired() {
	// countdown not set
	if(interval_end_ms == 0){
		return 1;

	// timer is bigger than interval
	} else if (t.read_ms() >= interval_end_ms){
		return 1;

	// not expired
	} else {
		return 0;
	}
}

void Countdown::countdown_ms(unsigned long ms) {
    t.stop();
    interval_end_ms = ms;
    t.reset();
    t.start();
}

void Countdown::countdown(int seconds) {
    countdown_ms((unsigned long)seconds * 1000L);
}

int Countdown::left_ms() {
    if(interval_end_ms - t.read_ms()){
      return interval_end_ms - t.read_ms();
    }
    
    return 0;
    
}
