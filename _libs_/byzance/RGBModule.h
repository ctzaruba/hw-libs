/*
 * RGBModule.h
 *
 *  Created on: 14. 6. 2018
 *      Author: martin
 */
#include "mbed.h"
#include "LedModule.h"

#ifndef BYZANCE_RGBMODULE_H_
#define BYZANCE_RGBMODULE_H_


class RGBModule{
public:

	RGBModule(PinName r, PinName g, PinName b, float period = 0.1, bool inverted = BYZANCE_LED_MODULE_INVERTED):_rgb_bus(r,g,b),_data_protect(1){
		_inverted = inverted;
		_rgb_bus = _get_color(LED_COLOR_BLACK);
		_data_changed = 0;
		_ticker.attach( callback(this, &RGBModule::_update), period );
	};

	~RGBModule(){
		_rgb_bus = _get_color(LED_COLOR_BLACK);
	}

	void set(uint8_t color, uint32_t sequence=1);

protected:

	BusOut _rgb_bus;

	Ticker _ticker;

	Semaphore _data_protect;

	uint8_t _color;

	uint32_t _sequence;


	bool _data_changed;

	bool _inverted;

	uint8_t _get_color(uint8_t color);

	void _update();
};


#endif /* BYZANCE_RGBMODULE_H_ */
