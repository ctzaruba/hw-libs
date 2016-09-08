#include "mbed.h"
#include "ByzanceJson.h"
#include "ByzanceLogger.h"

char ByzanceJson::validate(message_struct *msg, picojson::value& json){

	// zvaliduju příchozí data, jestli jsou JSON libovolného typu
	string err = picojson::parse(json, msg->payload);
	// validace proběhla bez problémů, je to JSON
	if(err.empty()){

		// příchozí JSON je typu OBJEKT
		if (json.is<picojson::object>()) {

			// zkontroluju, jestli je přítomen povinný label messageId
			if(json.contains("messageId")){
				return JSON_VALIDATOR_OK;

			// incomming json doesn't contain label messageId
			} else {
				return JSON_VALIDATOR_NOT_MSGID;
			}

		// incomming json isn't object
		} else {
			return JSON_VALIDATOR_NOT_OBJECT;
		}

	// incomming json isn't valid
	} else {
		return JSON_VALIDATOR_INVALID;
	}

}

void ByzanceJson::show(picojson::value& json){
	ByzanceLogger::debug("json: *** JSON VALUE *********************\n");
	const picojson::object& o = json.get<picojson::object>();
	for (picojson::object::const_iterator i = o.begin(); i != o.end(); ++i) {
		ByzanceLogger::debug("json: * %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
	}
	ByzanceLogger::debug("json: ************************************\n");
}

void ByzanceJson::show(picojson::object& json){
	ByzanceLogger::debug("json: *** JSON OBJECT ********************\n");
	for (picojson::object::const_iterator i = json.begin(); i != json.end(); ++i) {
		ByzanceLogger::debug("json: * %s - %s\n", i->first.c_str(), i->second.to_str().c_str());
	}
	ByzanceLogger::debug("json: ************************************\n");
}
