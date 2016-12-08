#ifndef BYZANCE_JSON_H
#define BYZANCE_JSON_H

#include "mbed.h"
#include "byzance_debug.h"
#include "byzance_config.h"
#include "MqttBuffer.h"
#include "picojson.h"
#include "error_codes.h"


class ByzanceJson {

	public:

		static uint32_t validate(message_struct *msg, picojson::value& json);
		static void 	show(picojson::value& json);
		static void 	show(picojson::object& json);

	protected:                              


	private:
		ByzanceJson() {};
		~ByzanceJson() {};
};

#endif /* BYZANCE_JSON_H */
