#ifndef KNOCK_H_
#define KNOCK_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

#include "MPU9150.h"

/**
* \class Knock
* \brief TO DO.
*
* description TO DO.
*/
class Knock {

	public:    
  
		Knock(PinName acc_sda, PinName acc_scl, PinName mic);
		~Knock();

		void attach_knock_detection(void (*function)(void));

		template<typename T>
		void attach_knock_detection(T *object, void (T::*member)(void)) {
			_knock_callback.attach(object, member);
		}

	protected:

		void thread_func();

		// accelerometer
		MPU9150 	_acc;

		// microphone
		AnalogIn	_mic;

		Ticker		_tick;

		Thread*		_thread;

	    Callback<void(void)>	_knock_callback;

	private:

};

#endif /* KNOCK_H_ */
