#if defined(TARGET_BYZANCE_WRLSKITG2) || \
    defined(TARGET_BYZANCE_BUSKITG2)

#include "DeviceG2Commands.h"

IntMem *DeviceG2Commands::_intmem;
Sender *DeviceG2Commands::_sender;

picojson::object*	DeviceG2Commands::_json_outcomming;

struct_config_device*	DeviceG2Commands::_config;

Callback<void(worker_result*)>	DeviceG2Commands::_req_done;

void DeviceG2Commands::init(picojson::object* json_outcomming, struct_config_device* config, IntMem* intmem, Sender *sender){
	
  _json_outcomming = json_outcomming;
	_config = config;  
  _intmem = intmem;
	_sender = sender;
}

uint32_t DeviceG2Commands::process(picojson::value& json_data_incomming, string& subtopic_incomming){
	BYZANCE_UNUSED_ARG(json_data_incomming);

	TOPIC_COMMANDS_TRACE("commands: callback\n");

	string subtopic0;
	string subtopic1;

	// rozparsuje nultý a první level subtopicu
	get_subpart(subtopic_incomming.c_str(), subtopic0, 0, '/');
	get_subpart(subtopic_incomming.c_str(), subtopic1, 1, '/');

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

			TOPIC_COMMANDS_INFO("commands: system/restart\n");

			/*
			 * Jediná výjimka, kdy se odpověď pošle dřív
			 */
			message_struct msg_out;



			// Dopnim status
			(*_json_outcomming)["status"] = picojson::value("ok");

			// serializace odpovědi
			string str = picojson::value(*_json_outcomming).serialize();
			TOPIC_COMMANDS_INFO("commands: restart response len = %d\n", str.length());

			/*****************************************************
			 *
			 *     ODESLÁNÍ ODPOVĚDI
			 *
			 *****************************************************/
			if(!str.empty()){
				message_struct msg_out;
				msg_out.payload = str.c_str();
				msg_out.topic += "command_out/system/restart";

				TOPIC_COMMANDS_INFO("commands: topic = %s, payload = %s\n", msg_out.topic.c_str(), msg_out.payload.c_str());

				// Odeslu odpoved hned, ptz odsud pujdu rovnou do restartu.
				ByzanceCore::_sender->send_msg(&msg_out);
			}else{
				TOPIC_COMMANDS_ERROR("Restart cmd: chyba serializace\n");
			}


			TOPIC_COMMANDS_INFO("commands: restart before wait\n");
			Thread::wait(500);
			HAL_NVIC_SystemReset();
			return ERROR_CODE_OK;

		/*****************************************************
		 *     SYSTEM -> PING
		 *****************************************************/
		} else if (subtopic1.compare("ping") == 0) {

			TOPIC_COMMANDS_INFO("commands: system/ping\n");
			TOPIC_COMMANDS_DEBUG("commands: ping\n");

			return ERROR_CODE_OK;

		/*****************************************************
		 *     SYSTEM -> UNKKNOWN SUBTOPIC
		 *****************************************************/
		} else {

			TOPIC_COMMANDS_ERROR("commands: unknown subtopic\n");
			return ERROR_CODE_UNKNOWN_TOPIC;
		}

	/*****************************************************
	 *
	 *     ***** TOPIC ERROR *****
	 *
	 *****************************************************/
	} else {

		TOPIC_COMMANDS_ERROR("commands: unknown subtopic\n");
		return ERROR_CODE_UNKNOWN_TOPIC;
	}

	TOPIC_COMMANDS_ERROR("commands: general error\n");
	return ERROR_CODE_GENERAL_ERROR;

}

#endif /* TARGETS DEFINED */
