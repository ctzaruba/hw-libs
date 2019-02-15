/*
 * UIController.h
 *
 *  Created on: 23. 1. 2019
 *      Author: martin
 */

#ifndef UICONTROLLER_H_
#define UICONTROLLER_H_

#include "EVSEPins.h"

enum{
	UIController_WAITING_FOR_CARD = 1,
	UIController_WAITING_FOR_CHECK,
	UIController_WAITING_FOR_CABLE,
	UIController_WAITING_FOR_LOCK,
	UIController_LOCKED_AND_CHARGING,
	UIController_WAITING_FOR_CARD_UNLOCK,
	UIController_WAITING_FOR_UNLOCK,
	UIController_CABLE_NOT_CONNECTED,
	UIController_VEHICLE_NOT_CONNECTED,
	UIController_CHARGING_CANCELED,
	UIController_CHARGING_DEINIT,
	UIController_CHARGING_INIT,
	UIController_INIT_FAIL
};

class UIController{
public:
	UIController():
		_stop_but_int(M_BUT1_DET),
		_start_but_int(M_BUT2_DET),
		_stop_but_bl(M_BUT1_BL),
		_start_but_bl(M_BUT2_BL)
	{
		_disp = new OledDisplaySSD1322(M_SPI_MOSI, M_SPI_MISO, M_SPI_CLK, M_DISP_DC, M_DISP_RST, M_DISP_CS);
		_disp->init();
		_disp->setVerticalMode(0);
		_disp->clear();
		_stop_but_int.rise(callback(this,&UIController::_stop_button_pushed));
		_start_but_int.rise(callback(this,&UIController::_start_button_pushed));
	}

	void attach_start_pushed(Callback< void(void)> func){
		_start_button_pushed_cb = func;
	}

	void attach_stop_pushed(Callback< void(void)> func){
		_stop_button_pushed_cb = func;
	}

	int set_state(uint8_t state){
		switch(state){
		case UIController_WAITING_FOR_CARD:
			_start_but_bl = 1;
			_stop_but_bl = 0;
			_disp->clear();
			_disp->drawString(0,0,"place the card",FONT_SIZE_8,255);
			break;
		case UIController_WAITING_FOR_CHECK:
			_start_but_bl = 1;
			_stop_but_bl = 0;
			_disp->clear();
			_disp->drawString(0,0,"card authentication...",FONT_SIZE_8,255);
			break;
		case UIController_WAITING_FOR_CABLE:
			_start_but_bl = 1;
			_stop_but_bl = 0;
			_disp->clear();
			_disp->drawString(0,0,"connect the cable",FONT_SIZE_8,255);
			_disp->drawString(0,9,"to the charger",FONT_SIZE_8,255);
			_disp->drawString(0,18,"and vehicle",FONT_SIZE_8,255);
			_disp->drawString(0,36,"then press START",FONT_SIZE_8,255);
			break;
		case UIController_WAITING_FOR_LOCK:
			_start_but_bl = 1;
			_stop_but_bl = 0;
			_disp->clear();
			_disp->drawString(0,0,"locking cable...",FONT_SIZE_8,255);
			break;
		case UIController_LOCKED_AND_CHARGING:
			_start_but_bl = 0;
			_stop_but_bl = 1;
			_disp->clear();
			_disp->drawString(0,0,"charging...",FONT_SIZE_8,255);
			_disp->drawString(0,18,"to cancel",FONT_SIZE_8,255);
			_disp->drawString(0,27,"press STOP",FONT_SIZE_8,255);
			break;
		case UIController_WAITING_FOR_CARD_UNLOCK:
			_start_but_bl = 0;
			_stop_but_bl = 1;
			_disp->clear();
			_disp->drawString(0,0,"place the card",FONT_SIZE_8,255);
			_disp->drawString(0,9,"to unlock",FONT_SIZE_8,255);
			break;
		case UIController_WAITING_FOR_UNLOCK:
			_start_but_bl = 0;
			_stop_but_bl = 1;
			_disp->clear();
			_disp->drawString(0,0,"unlocking...",FONT_SIZE_8,255);
			break;
		case UIController_CABLE_NOT_CONNECTED:
			_start_but_bl = 1;
			_stop_but_bl = 0;
			_disp->clear();
			_disp->drawString(0,0,"cable not connected",FONT_SIZE_8,255);
			_disp->drawString(0,9,"connect it",FONT_SIZE_8,255);
			_disp->drawString(0,27,"then press START",FONT_SIZE_8,255);
			_disp->drawString(0,36,"or STOP to cancel",FONT_SIZE_8,255);
			break;
		case UIController_VEHICLE_NOT_CONNECTED:
			_start_but_bl = 1;
			_stop_but_bl = 0;
			_disp->clear();
			_disp->drawString(0,0,"vehicle not connected",FONT_SIZE_8,255);
			_disp->drawString(0,9,"connect it",FONT_SIZE_8,255);
			_disp->drawString(0,27,"then press START",FONT_SIZE_8,255);
			_disp->drawString(0,36,"or STOP to cancel",FONT_SIZE_8,255);
			break;
		case UIController_CHARGING_CANCELED:
			_start_but_bl = 0;
			_stop_but_bl = 1;
			_disp->clear();
			_disp->drawString(0,0,"charging canceled",FONT_SIZE_8,255);
			_disp->drawString(0,18,"press STOP",FONT_SIZE_8,255);
			break;
		case UIController_INIT_FAIL:
			_start_but_bl = 0;
			_stop_but_bl = 1;
			_disp->clear();
			_disp->drawString(0,0,"charging init failed",FONT_SIZE_8,255);
			_disp->drawString(0,18,"press STOP to unlock",FONT_SIZE_8,255);
			break;
		case UIController_CHARGING_DEINIT:
			_start_but_bl = 0;
			_stop_but_bl = 1;
			_disp->clear();
			_disp->drawString(0,0,"deinitialization...",FONT_SIZE_8,255);
			//_disp->drawString(0,18,"overte se kartou",FONT_SIZE_8,255);
			break;

		case UIController_CHARGING_INIT:
			_start_but_bl = 1;
			_stop_but_bl = 0;
			_disp->clear();
			_disp->drawString(0,0,"initialization...",FONT_SIZE_8,255);
			//_disp->drawString(0,18,"overte se kartou",FONT_SIZE_8,255);
			break;
		default:
			return -1;
		}
	}

protected:
	//buttons and backlight
	InterruptIn _stop_but_int;
	InterruptIn _start_but_int;
	DigitalOut _stop_but_bl;
	DigitalOut _start_but_bl;

	Callback< void(void)> _stop_button_pushed_cb;
	Callback< void(void)> _start_button_pushed_cb;

	//display
	OledDisplaySSD1322 *_disp;

	void _stop_button_pushed(){
		if(_stop_button_pushed_cb){
			_stop_button_pushed_cb.call();
		}
	}

	void _start_button_pushed(){
		if(_start_button_pushed_cb){
			_start_button_pushed_cb.call();
		}
	}

};



#endif /* UICONTROLLER_H_ */
