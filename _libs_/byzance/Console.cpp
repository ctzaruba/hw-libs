#include "Console.h"

#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E)
bool Console::error(const char* format, ...){

	char buffer[CONSOLE_MESSAGE_SIZE];

	// sprintf to buffer
	va_list args;
	va_start (args, format);
	vsnprintf (buffer, CONSOLE_MESSAGE_SIZE, format, args);
	va_end (args);

	Console::send(CONSOLE_LOGTYPE_ERROR, buffer);

	return 0;
}

bool Console::warn(const char* format, ...){

	char buffer[128];

	// sprintf to buffer
	va_list args;
	va_start (args, format);
	vsnprintf (buffer, CONSOLE_MESSAGE_SIZE, format, args);
	va_end (args);

	Console::send(CONSOLE_LOGTYPE_WARN, buffer);

	return 0;
}

bool Console::info(const char* format, ...){

	char buffer[CONSOLE_MESSAGE_SIZE];

	// sprintf to buffer
	va_list args;
	va_start (args, format);
	vsnprintf (buffer, CONSOLE_MESSAGE_SIZE, format, args);
	va_end (args);

	Console::send(CONSOLE_LOGTYPE_INFO, buffer);

	return 0;
}

bool Console::log(const char* format, ...){

	char buffer[CONSOLE_MESSAGE_SIZE];

	// sprintf to buffer
	va_list args;
	va_start (args, format);
	vsnprintf (buffer, CONSOLE_MESSAGE_SIZE, format, args);
	va_end (args);

	Console::send(CONSOLE_LOGTYPE_LOG, buffer);

	return 0;
}

bool Console::send(Logtype_t type, char* data){

	// create JSON
	picojson::object json;
	switch(type){
	case CONSOLE_LOGTYPE_ERROR:
		json["error"] = picojson::value(data);
		break;
	case CONSOLE_LOGTYPE_WARN:
		json["warn"] = picojson::value(data);
		break;
	case CONSOLE_LOGTYPE_INFO:
		json["info"] = picojson::value(data);
		break;
	case CONSOLE_LOGTYPE_LOG:
		json["log"] = picojson::value(data);
		break;
	}

	string str = picojson::value(json).serialize();

	message_struct 	msg;
	msg.topic+="console_out";
	msg.payload = str;

// TODO: DODAT PODPORU SENDERU
#if defined(TARGET_BYZANCE_YODAG2)
	ByzanceClient::send_message(DEVTYPE_YODA, &msg);
#endif

	return 0;
}

#endif /* TARGET_BYZANCE_YODAG2 */
