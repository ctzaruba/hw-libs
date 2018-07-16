#include "iButton.h"

REGISTER_DEBUG(iButton);

Callback<void(char*)> iButton::_button_found_callback;

iButton::iButton(PinName pin, PinName green, PinName red): _reader(pin), _led_grn(green), _led_red(red){
	/*
	this.pin=pin;
	this.green=green;
	this.red=red;

	ds = new OneWire(pin);
	DigitalOut REDLED(red);
	DigitalOut GREENLED(green);

	*/

	__TRACE("class created\n");

	t.attach(callback(this,&iButton::check_button), 0.1);

}


/*
void iButton::callBack()
{
  getKeyCode();
  if(keyStatus==3){
    GREENLED=1; REDLED=0;
    uint8_t i;
    to_computer("%02X",addr[7]);
        for( i = 6; i >0; i--) {
          to_computer(":");
          to_computer("%02X",addr[i]);
        }
    }
    else { to_computer("%d",keyStatus); GREENLED=0; REDLED=1;}



  to_computer("\n");
   
}
*/

void iButton::check_button(){
  //present = 0;
  //keyStatus=0;

  if ( !_reader.search(_addr)) {
      _reader.reset_search();
      __ERROR("reader not found\n");
      return;
  }


  if (OneWire::crc8(_addr, 7) != _addr[7]) {
      //keyStatus=1;
	  __ERROR("CRC failed\n");
      return;
  }

  if (_addr[0] != 0x01) {
      //keyStatus=2;
	  __ERROR("addr error\n");
      return;
  }
  //keyStatus=3;

  // TODO: change colors

  char tmp[8];

	sprintf(_code, "");

	for(int i = 7; i >0; i--) {
		sprintf(tmp, "%02X", (unsigned int)_addr[i]);
		strcat(_code, tmp);
	}
    //}
    //else { to_computer("%d",keyStatus); GREENLED=0; REDLED=1;}



  __TRACE("code is = %s\n", _code);


  /*
   * button found
   * call callback only if code has changed
   */
  if(_button_found_callback){
	  _button_found_callback.call(_code);
  }

  _reader.reset();
}

void iButton::attach_button_found(void (*function)(char*)) {
	iButton::_button_found_callback = callback(function);
}


