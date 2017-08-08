#if defined(TARGET_BYZANCE_YODAG3E)

#include "Connector.h"

Connector::Connector(Serial *serial){

	_serial = serial;
	_serial->baud(115200);
	_serial->attach(callback(this, &Connector::received_char), Serial::RxIrq);

}

int Connector::read(char* msg){

	size_t len;

	if(_msg_valid){

		strcpy(msg, _msg.c_str());
		_msg_valid = false;

		len = _msg.length();
		_msg.clear();

		return len;

	} else {
		return -1;
	}
}

int Connector::write(const char* format, ...){

	char buffer[CONNECTOR_MESSAGE_SIZE];

	size_t size = 0;

	// sprintf to buffer
	va_list args;
	va_start (args, format);
	size += vsnprintf (buffer, CONNECTOR_MESSAGE_SIZE, format, args);
	CONNECTOR_TRACE("connector: size=%u\n", size);
	va_end (args);

	// in case that buffer ends with "/r" or "/n" or "/r/n", put "/r/n" to the end of the message
	// todo implement

	_serial->printf(buffer);

	return 0;

}

void Connector::attach_incomming(void (*function)(void)) {
	_msg_incomming = function;
}

void Connector::received_char(){

	char c = 0;

	c = _serial->getc();
	if(c=='\n'){

		_msg_valid = true;

		if(_msg_incomming){
			_msg_incomming.call();
		}

	} else if(c=='\r') {
		// ignoruje \r
	} else {
		_msg += c;
	}
}

#endif /* TARGETS_DEFINED */
