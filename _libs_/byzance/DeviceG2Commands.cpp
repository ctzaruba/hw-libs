#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Commands.h"

char DeviceG2Commands::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming, IntMem *intmem){
	BYZANCE_UNUSED_ARG(json_data_incomming);

	ByzanceLogger::info("commands: callback\n");

	string subtopic0;
	string subtopic1;

	// rozparsuje nultý a první level subtopicu
	get_subtopic(subtopic_incomming.c_str(), subtopic0, 0);
	get_subtopic(subtopic_incomming.c_str(), subtopic1, 1);

	/*****************************************************
	 *
	 *     TOPIC SYSTEM
	 *
	 *****************************************************/
	if (subtopic0.compare("system") == 0) {

		/*****************************************************
		 *     SYSTEM -> RESTART
		 *****************************************************/
		if (subtopic1.compare("restart") == 0) {

			ByzanceLogger::info("commands: system/restart\n");
			ByzanceLogger::debug("commands: restarting\n");

			wait_ms(500);
			HAL_NVIC_SystemReset();

		/*****************************************************
		 *     SYSTEM -> PING
		 *****************************************************/
		} else if (subtopic1.compare("ping") == 0) {

			ByzanceLogger::info("commands: system/ping\n");
			ByzanceLogger::debug("commands: ping\n");

			return COMMAND_OK;

		/*****************************************************
		 *     SYSTEM -> UNKKNOWN SUBTOPIC
		 *****************************************************/
		} else {

			ByzanceLogger::error("commands: unknown subtopic\n");
			return COMMAND_UNKNOWN_SUBTOPIC;
		}

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		ByzanceLogger::error("commands: unknown subtopic\n");
		return COMMAND_UNKNOWN_SUBTOPIC;
	}

	ByzanceLogger::error("commands: general error\n");
	return COMMAND_GENERAL_ERROR;

}

#endif
