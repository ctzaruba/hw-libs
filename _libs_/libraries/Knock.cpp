#include "Knock.h"

REGISTER_DEBUG(Knock);

Knock::Knock(PinName acc_sda, PinName acc_scl, PinName mic):
	_acc(acc_sda, acc_scl),
	_mic(mic)
{

	_acc.set_Ascale(AFS_2G);
	_acc.set_Gscale(GFS_250DPS);

	//_tick.attach(callback(this, &Knock::tick), 0.001);

	_thread = new Thread(osPriorityLow, 1024);
	_thread->start(callback(this, &Knock::thread_func));

}

Knock::~Knock(){

}

float mic_val;

void Knock::thread_func(){

	while(1){

		// meas accelerometer
		_acc.update_motion();

		mic_val = _mic.read();

		__TRACE("mic_val = %f\n", mic_val);

		// meas microphone
		if(mic_val>0.5){

			__TRACE("calling callback\n");

			// call callback
			if(_knock_callback){
				_knock_callback.call();
			}
		}

		Thread::wait(100);
		__TRACE("running...\n");
	}

}

void Knock::attach_knock_detection(void (*function)(void)) {
	_knock_callback = callback(function);
}
