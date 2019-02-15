/*
 * MCP3002.h
 *
 *  Created on: 7. 11. 2018
 *      Author: martin
 */

#ifndef MCP3002_H_
#define MCP3002_H_

#include "mbed.h"

class MCP3002{
public:
	MCP3002(PinName mosi, PinName miso, PinName sclk, PinName cs,int frequency = 1000000):_spi(mosi,miso,sclk),_cs(cs){
		_spi.format(8,0);
		_spi.frequency(frequency);
		_cs = 1;
	}

	float get_channel(int channel){
		uint8_t out[2] = {0,0};
		char mask = 0x68;
		if(channel == 0){
			mask = 0x68;
		}else{
			mask = 0x78;
		}
		_cs = 0;
		int rc = _spi.write(&mask, 1, (char*)&out,2);
		_cs = 1;
		wait_us(10);
		uint16_t out2 = (out[0]<<8)|out[1];
		//printf("get channel1 rc = %d and data = %f\n",rc,out2/1023.0);
		return out2/1023.0;
	}




protected:
	SPI _spi;
	DigitalOut _cs;
};



#endif /* MCP3002_H_ */
