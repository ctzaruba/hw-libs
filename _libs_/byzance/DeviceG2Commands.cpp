#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Commands.h"

void DeviceG2Commands::process(picojson::value& json_data_incomming, picojson::object& json_object_outcomming, string& subtopic_incomming){
	BYZANCE_UNUSED_ARG(json_data_incomming);

	ByzanceLogger::info("COMMANDS CALLBACK\n");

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

			ByzanceLogger::log("matched topic command/system/restart\n");

			json_object_outcomming["status"] = picojson::value("ok");

			ByzanceLogger::info("Restarting\n");

			/*
			 * TODO: vyřešit, jak device odpoví na restart
			 */

			wait_ms(500);
			HAL_NVIC_SystemReset();

		/*****************************************************
		 *     SYSTEM -> PING
		 *****************************************************/
		} else if (subtopic1.compare("ping") == 0) {

			ByzanceLogger::log("matched topic command/system/ping\n");

			ByzanceLogger::debug("Ping\n");

			json_object_outcomming["status"] = picojson::value("ok");
		}

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		// unknown subtopic
		ByzanceLogger::error("*** ERROR: unknown subtopic\n");
		json_object_outcomming["status"] = picojson::value("error");
		json_object_outcomming["error"] = picojson::value("unknown subtopic");
	}

}

#endif
