#if defined(TARGET_BYZANCE_YODAG3E)

#include "Connector.h"

Connector::Connector(Serial *serial){

	_serial = serial;
	_serial->baud(115200);
	_serial->attach(callback(this, &Connector::received_char), Serial::RxIrq);

}

void Connector::prefix(char* prefix){
	strcpy(_prefix, prefix);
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

	char	buffer[CONNECTOR_MESSAGE_SIZE];
	char	tmp[8];

	uint8_t	crc8 = 0;

	size_t size = 0;

	strcat(buffer, _prefix);
	strcat(buffer, (char*)':');

	// sprintf to buffer
	va_list args;
	va_start (args, format);
	size += vsnprintf (buffer, CONNECTOR_MESSAGE_SIZE, format, args);
	CONNECTOR_TRACE("connector: size=%u\n", size);
	va_end (args);

	// trim all \r or \n characters (or all combinations) from the end of the string
	// if e.g. size == 10, indexes are 0..9 so last item has index == size-1
	for(int i = size-1; i>=0; i--){
		if((buffer[i]=='\r')||(buffer[i]=='\n')){
			buffer[i]=0x00;
			CONNECTOR_TRACE("connector: removed char at pos =%u\n", i);
		} else {
			CONNECTOR_TRACE("connector: trim ok\n");
			break;
		}
	}

	// calc msg CRC
	for(uint16_t i = 0; i < strlen(buffer); i++){
		crc8 ^= buffer[i];
	}
	CONNECTOR_TRACE("connector: crc = %d\n", crc8);

	// stick it to the end of the message
	sprintf(tmp, "#%02X\n", crc8);
	strcat(buffer, tmp);

	// send it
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

		// find last #
		size_t pos = _msg.find_last_of("#");
		if(pos==string::npos){
			CONNECTOR_TRACE("connector: no CRC found, delete msg\n");
			//_msg.clear();
			//return;
		}

		CONNECTOR_TRACE("connector: crc pos = %u\n", pos);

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
