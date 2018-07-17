#include "iButton.h"

REGISTER_DEBUG(iButton);

Callback<void(char*)> iButton::_button_found_callback;

iButton::iButton(PinName reader, PinName led_grn, PinName led_red): _reader(reader), _led_grn(led_grn), _led_red(led_red){

	__TRACE("class created\n");

	t.attach(callback(this,&iButton::check_button), 0.1);
	tBlock.attach(callback(this,&iButton::red_light), 15);
	_led_red=1;
	_led_grn=0;
}

void iButton::check_button(){


  if ( !_reader.search(_addr)) {
      _reader.reset_search();
      return;
  }


  if (OneWire::crc8(_addr, 7) != _addr[7]) {
      return;
  }

  if (_addr[0] != 0x01) {
      return;
  }



  char tmp[8];
	sprintf(_code, "");

	for(int i = 7; i >0; i--) {
		sprintf(tmp, "%02X", (unsigned int)_addr[i]);
		strcat(_code, tmp);
	}


  if(strncmp(_code,_lastCode,7)){
	  if(_button_found_callback){
	  _button_found_callback.call(_code);
  }
	  sprintf(_lastCode, "");
	  strcat(_lastCode, _code);

	  _led_red=0;
	  _led_grn=1;

  }




  _reader.reset();
}

void iButton::attach_button_found(void (*function)(char*)) {
	iButton::_button_found_callback = callback(function);
}

bool iButton::check_reader() {
	if(_reader.reset()){
	return true;}
	else return false;
}

void iButton::red_light(){
	_led_red=1;
	_led_grn=0;
}
