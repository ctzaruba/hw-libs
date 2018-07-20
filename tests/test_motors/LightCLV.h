/*
 * LightCLV.h
 *
 *  Created on: 19. 7. 2018
 *      Author: Viktor
 */

#ifndef LIGHTCLV_H_
#define LIGHTCLV_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

REGISTER_DEBUG(LIGHT_CLV);


#define		CLV_LIGHT_CURRENT_AVG ((uint16_t) 8)


enum{
	LIGHT_CLV_STATUS_OK = 0,
	LIGHT_CLV_STATUS_LOW_CURRENT,
	LIGHT_CLV_STATUS_HIGH_CURRENT,
	LIGHT_CLV_STATUS_HW_PROBLEM,
};

class LightCLV {

private:
	DigitalOut 	* light_rele;
	AnalogIn	* current_meas;

	uint16_t	current_buff[CLV_LIGHT_CURRENT_AVG];
	uint16_t	current_avg;
	uint16_t 	i;



public:
	LightCLV(PinName pin_rele, PinName pin_current){

		light_rele = new DigitalOut(pin_rele);
		current_meas = new AnalogIn(pin_current);
		i = 0;
	};


	void state_machine(void){

		if(i >= CLV_LIGHT_CURRENT_AVG){
			i = 0;
			current_avg = 0;

			for(uint16_t j = 0; j < CLV_LIGHT_CURRENT_AVG; j++){
				current_avg += current_buff[j];
			}
			current_avg /= CLV_LIGHT_CURRENT_AVG;

		}
		current_buff[i] = current_meas->read_u16();

		return;
	}

	uint8_t lighting_active(bool active){
		light_rele->write(active ? 1 : 0);
		return 0;
	}


	uint8_t status(void){
		__TRACE("Current: %5d\n", current_avg);

		// Make some decision
		if (current_avg < 20000){
			__DEBUG("Value below normal range (hardware problem): %5d\n", current_avg);
			return LIGHT_CLV_STATUS_HW_PROBLEM;
		} else if(current_avg < 28000){
			__DEBUG("Current too low: %5d\n", current_avg);
			return LIGHT_CLV_STATUS_LOW_CURRENT;
		} else if(current_avg < 35000){
			__DEBUG("Current in usual range: %5d\n", current_avg);
			return LIGHT_CLV_STATUS_OK;
		} else {
			__DEBUG("Current too high: %5d\n", current_avg);
			return LIGHT_CLV_STATUS_HIGH_CURRENT;
		}

		return 0;
	}

};

#endif /* LIGHTCLV_H_ */
