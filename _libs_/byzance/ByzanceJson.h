#ifndef BYZANCE_JSON_H
#define BYZANCE_JSON_H

#include "mbed.h"
#include "ByzanceConfig.h"
#include "MqttBuffer.h"
#include "picojson.h"
#include "ByzanceLogger.h"

/*
 * TODO asi se to pak přesune do samostatné třídy
 */
typedef enum
{
	JSON_VALIDATOR_OK			= 0x00,
	JSON_VALIDATOR_INVALID		= 0x01,
	JSON_VALIDATOR_NOT_MSGID	= 0x02,
	JSON_VALIDATOR_NOT_OBJECT	= 0x03,
	JSON_VALIDATOR_OTHER		= 0x04
} JsonValidator_TypeDef;

class ByzanceJson {

	public:

		static char validate(message_struct *msg, picojson::value& json);
		static void show(picojson::value& json);
		static void show(picojson::object& json);

	protected:                              


	private:
		ByzanceJson() {};
		~ByzanceJson() {};
};

#endif /* BYZANCE_JSON_H */
