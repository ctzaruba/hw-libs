#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2Device.h"

void YodaG2Device::Parse(MQTT::MessageData& md){

	// připraví odchozí json typu objekt
	picojson::object json_outcomming;

	ByzanceLogger::debug("DEVICE CALLBACK\n");
  


}

#endif
