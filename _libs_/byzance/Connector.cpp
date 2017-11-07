#include "Connector.h"

Connector::Connector(Serial *serial){

	_serial = serial;
	_serial->baud(115200);

	// attach incomming serial interrupt
	_serial->attach(callback(this, &Connector::_received_char), Serial::RxIrq);

}

int Connector::read(char* msg){

	size_t len;

	if(_msg_valid){

		len = _msg.length();

		if(!len) return -1;

		strcpy(msg, _msg.c_str());
		_msg_valid = false;

		_msg.clear();

		return len;
	}


	return -1;

}

int Connector::write(const char* format, ...){

	char	buffer[CONNECTOR_MESSAGE_SIZE];
	char	tmp[8];

	uint8_t	crc8 = 0;

	size_t size = 0;

	buffer[0] = 0x00;

	// sprintf to buffer
	va_list args;
	va_start (args, format);
	size += vsnprintf (buffer, CONNECTOR_MESSAGE_SIZE, format, args);
	CONNECTOR_TRACE("connector: write: size=%u\n", size);
	va_end (args);

	// trim original line endings
	trim_crlf(buffer);

	// calc msg CRC
	crc8 = calc_crc(buffer);

	CONNECTOR_TRACE("connector: write: crc = %d, len=%d\n", crc8, strlen(buffer));

	// stick crc to the end of the message
	// add crlf
	sprintf(tmp, "#%02X\r\n", crc8);
	strcat(buffer, tmp);

	CONNECTOR_TRACE("connector: write: after crc and newline: msg = %s, len=%d\n", buffer, strlen(buffer));

	// send it
	_serial->printf(buffer);

	return 0;

}

int Connector::lock(){
	if(_locked)
		return -1;
	_locked = true;
	return 0;
	//_serial->attach(0);
}

int Connector::unlock(){
	_locked = false;

	//_serial->attach(callback(this, &Connector::_received_char), Serial::RxIrq);
}

void Connector::attach_incomming(void (*function)(void)) {
	_msg_incomming = function;
}

bool Connector::get_locked(){
	return _locked;
}

void Connector::_received_char(){

	// todo: implement double buffer

	// detach interrupt
	_serial->attach(0);

	char c = 0;

	c = _serial->getc();
	if(c=='\n'){

		CONNECTOR_TRACE("connector: _received_char: new msg = %s, len = %d\n", _msg.c_str(), _msg.length());

		// find last #
		size_t pos = _msg_buffered.find_last_of("#");
		if(pos==string::npos){
			CONNECTOR_TRACE("connector: _received_char: no CRC found\n");

			//_msg.clear();
			//return;
		} else {

			CONNECTOR_TRACE("connector: _received_char: crc pos = %u\n", pos);

			// copy from pos+1 (after hashtag) to the end
			string crc = _msg_buffered.substr(pos+1);

			// cut off crc from the end of the message
			_msg_buffered.assign(_msg_buffered.substr(0, pos));

			CONNECTOR_TRACE("connector: _received_char: msg after trim = %s\n", _msg.c_str());

			uint8_t crc_received = 0;

			crc_received = calc_crc(_msg_buffered.c_str());

			CONNECTOR_TRACE("connector: _received_char: crc received = %02X, expected = %s\n", crc_received, crc.c_str());
		}
		while(!lock());
			Thread::wait(1);
		_msg.clear();
		_msg = _msg_buffered;
		_msg_buffered.clear();
		//_msg += "\n";

		unlock();

		_msg_valid = true;
		if(_msg_incomming){
			_msg_incomming.call();
		}

	} else if(c=='\r') {
		// ignoruje \r
	} else {
		_msg_buffered += c;
	}

	// attach incomming serial interrupt
	_serial->attach(callback(this, &Connector::_received_char), Serial::RxIrq);

}
