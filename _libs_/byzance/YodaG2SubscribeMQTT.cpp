#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2SubscribeMQTT.h"

void YodaG2SubscribeMQTT::subscribe(){

	int rc;

	 /*
	 * Subscribe to DIGITAL_IN subtopic
	 */
	static char topic_digital[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_digital, sizeof(topic_digital), "yoda_%s/digital_in/+", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_digital);
	do{
		rc = Byzance::_client->subscribe(topic_digital, MQTT::QOS1, &Byzance::mqtt_packet_received);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_digital, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to ANALOG_IN subtopic
	 */
	static char topic_analog[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_analog, sizeof(topic_analog), "yoda_%s/analog_in/+", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_analog);
	do{
		rc = Byzance::_client->subscribe(topic_analog, MQTT::QOS1, &Byzance::mqtt_packet_received);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_analog, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to MESSAGE_IN subtopic
	 */
	static char topic_message[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_message, sizeof(topic_message), "yoda_%s/message_in/+", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_message);
	do{
		rc = Byzance::_client->subscribe(topic_message, MQTT::QOS1, &Byzance::mqtt_packet_received);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_message, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Používají se topicy command_in a command_out.
	 * Pokud do nějakého topicu něco pošlu a jsem do něho subscribovaný, tak mi to dojde zpátky.
	 * To úplně nechci, proto se subscribuju jenom do topicu command_in (z pohledu yody)
	 * a topic command_out nesubscribuju a v příslušném místě tam jenom nasypu odpověď.
	 */

	/*
	 * Subscribe to COMMAND_IN subtopic
	 */
	static char topic_command[MQTT_MAX_TOPIC_SIZE];
	sprintf(topic_command, "yoda_%s/command_in/#", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_command);
	do{
		rc = Byzance::_client->subscribe(topic_command, MQTT::QOS1, &Byzance::mqtt_packet_received);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_command, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to SETTINGS_IN subtopic
	 */
	static char topic_settings[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_settings, sizeof(topic_settings), "yoda_%s/settings_in/+", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_settings);
	do{
		rc = Byzance::_client->subscribe(topic_settings, MQTT::QOS1, &Byzance::mqtt_packet_received);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_settings, rc);
			wait_ms(100);
		}
	} while(rc);


	/*
	 * Subscribe to INFO_IN subtopic
	 */
	static char topic_info[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_info, sizeof(topic_info), "yoda_%s/info_in/+", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_info);
	do{
		rc = Byzance::_client->subscribe(topic_info, MQTT::QOS1, &Byzance::mqtt_packet_received);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_info, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to DEBUG_IN subtopic
	 */
	static char topic_debug[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_debug, sizeof(topic_debug), "yoda_%s/debug_in/#", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_debug);
	do{
		rc = Byzance::_client->subscribe(topic_debug, MQTT::QOS1, &Byzance::mqtt_packet_received);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)n", topic_debug, rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to DEVICE_IN subtopic
	 */
	static char topic_device[MQTT_MAX_TOPIC_SIZE];
	snprintf(topic_device, sizeof(topic_device), "yoda_%s/device_in/#", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", topic_device);
	do{
		rc = Byzance::_client->subscribe(topic_device, MQTT::QOS1, &Byzance::mqtt_device_topic);
		if(rc){
			ByzanceLogger::debug("client: subscribe to topic %s failed (err=%d)\n", topic_device, rc);
			wait_ms(100);
		}
	} while(rc);

}

#endif /* TARGET_BYZANCE_YODAG2 */
