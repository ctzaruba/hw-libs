/*
 * NoiseMeter.h
 *
 *  Created on: 19. 11. 2018
 *      Author: martin
 */

#ifndef NOISEMETER_H_
#define NOISEMETER_H_

#define NOISEMETER_SAMPLE_LENGTH 256
#define NOISEMETER_FILTERING_COEFF 0.999

class NoiseMeter{
public:
	NoiseMeter(PinName mic_in,EventQueue* queue = NULL, uint32_t period = 20): _mic(mic_in){
		if(queue != NULL){
			queue->call_every(period, callback(this,&NoiseMeter::loop));
		}
	}

	float get_level(){
		return _level;
	}

	void loop(){
		const float read_offset = 0.38;
		static bool first_run = 1;
		float value = 0;

		for(int i = 0; i < NOISEMETER_SAMPLE_LENGTH;i++){
			wait_us(1);
			value+=(abs(_mic.read()-read_offset));

		}
		value = 3.3*value/NOISEMETER_SAMPLE_LENGTH;
		value = 12.5*log(value)+80.5;

		if(first_run){
			_level = value;
			first_run = 0;
		}

		_level = NOISEMETER_FILTERING_COEFF*_level + (1.0-NOISEMETER_FILTERING_COEFF)*value;
	}

private:
	AnalogIn _mic;
	float _level;
};


#endif /* NOISEMETER_H_ */
