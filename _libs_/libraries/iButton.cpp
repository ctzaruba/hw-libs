#include "iButton.h"

REGISTER_DEBUG(iButton);


iButton::iButton(PinName readerIn, PinName readerOut, PinName led_grn, PinName led_red): _led_grn(led_grn), _led_red(led_red){

	__TRACE("class OneWireInterface::Twowire created\n");

	_reader = new TwoWire(readerIn, readerOut);

	t.attach(callback(this,&iButton::check_button), 0.1);

	_led_red=1;
	_led_grn=0;
}

iButton::iButton(PinName reader, PinName led_grn, PinName led_red): _led_grn(led_grn), _led_red(led_red){

	__TRACE("class OneWireInterface::OneWire created\n");

	_reader = new OneWire(reader);

	t.attach(callback(this,&iButton::check_button), 0.1);

	_led_red=1;
	_led_grn=0;
}



void iButton::check_button(){

	// note: check button is called by ticker -> log doesnt work

	if (!_reader->search(_addr)) {
		_reader->reset_search();
		return;
	}


	if (OneWireInterface::crc8(_addr, 7) != _addr[7]) {
		return;
	}

	if (_addr[0] != 0x01) {
		return;
	}

	// clean buffer
	char tmp[8];
	sprintf(_code, "");

	// print code to buffer
	for(int i = 7; i >0; i--) {
		sprintf(tmp, "%02X", (unsigned int)_addr[i]);
		strcat(_code, tmp);
	}

	// check and call callback only if code has changed
	if(strncmp(_code, _lastCode, 7)){

		if(_button_found_callback){
			_button_found_callback.call(_code);
		}

		strcpy(_lastCode, _code);

		_led_red=0;
		_led_grn=1;

		tBlock.attach(callback(this,&iButton::red_light), 15);

	}

	_reader->reset();
}

void iButton::attach_button_found(void (*function)(char*)) {
	iButton::_button_found_callback = callback(function);
}

bool iButton::check_reader() {

	if(_reader->reset()){
		return true;
	}

	return false;

}

void iButton::red_light(){
	_led_red=1;
	_led_grn=0;
}
