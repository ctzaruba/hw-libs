#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2SubscribeMQTT.h"

void YodaG2SubscribeMQTT::subscribe(){

	int rc;

	 /*
	 * Subscribe to DIGITAL subtopic
	 */
	static char digitalInTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(digitalInTopic, sizeof(digitalInTopic), "yoda_%s/digital_in/+", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", digitalInTopic);
	do{
		rc = Byzance::_client->subscribe(digitalInTopic, MQTT::QOS1, &Byzance::mqtt_digital_inputs_message_arrived);
		if(rc){
			ByzanceLogger::debug("client: subscribe failed (err=%d)\n", rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to ANALOG subtopic
	 */
	static char analogInTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(analogInTopic, sizeof(analogInTopic), "yoda_%s/analog_in/+", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", analogInTopic);
	do{
		rc = Byzance::_client->subscribe(analogInTopic, MQTT::QOS1, &Byzance::mqtt_analog_inputs_message_arrived);
		if(rc){
			ByzanceLogger::debug("client: subscribe failed (err=%d)\n", rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to MESSAGE subtopic
	 */
	static char messageInTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(messageInTopic, sizeof(messageInTopic), "yoda_%s/message_in/+", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", messageInTopic);
	do{
		rc = Byzance::_client->subscribe(messageInTopic, MQTT::QOS1, &Byzance::mqtt_message_inputs_message_arrived);
		if(rc){
			ByzanceLogger::debug("client: subscribe failed (err=%d)\n", rc);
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
	 * Subscribe to COMMAND subtopic
	 */
	static char commandTopic[MQTT_MAX_TOPIC_SIZE];
	sprintf(commandTopic, "yoda_%s/command_in/#", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", commandTopic);
	do{
		rc = Byzance::_client->subscribe(commandTopic, MQTT::QOS1, &Byzance::mqtt_packet_received);
		if(rc){
			ByzanceLogger::debug("client: subscribe failed (err=%d)\n", rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to SETTINGS subtopic
	 */
	static char settingsTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(settingsTopic, sizeof(settingsTopic), "yoda_%s/settings_in/+", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", settingsTopic);
	do{
		rc = Byzance::_client->subscribe(settingsTopic, MQTT::QOS1, &Byzance::mqtt_packet_received);
		if(rc){
			ByzanceLogger::debug("client: subscribe failed (err=%d)\n", rc);
			wait_ms(100);
		}
	} while(rc);


	/*
	 * Subscribe to INFO subtopic
	 */
	static char infoTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(infoTopic, sizeof(infoTopic), "yoda_%s/info_in/+", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", infoTopic);
	do{
		rc = Byzance::_client->subscribe(infoTopic, MQTT::QOS1, &Byzance::mqtt_packet_received);
		if(rc){
			ByzanceLogger::debug("client: subscribe failed (err=%d)\n", rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to DEBUG subtopic
	 */
	static char debugTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(debugTopic, sizeof(debugTopic), "yoda_%s/debug_in/#", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", debugTopic);
	do{
		rc = Byzance::_client->subscribe(debugTopic, MQTT::QOS1, &Byzance::mqtt_debug_arrived);
		if(rc){
			ByzanceLogger::debug("client: subscribe failed (err=%d)n", rc);
			wait_ms(100);
		}
	} while(rc);

	/*
	 * Subscribe to DEVICE subtopic
	 */
	static char deviceTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(deviceTopic, sizeof(deviceTopic), "yoda_%s/device_in/#", Byzance::_fullID);
	ByzanceLogger::debug("client: subscribe to topic %s\n", deviceTopic);
	do{
		//odkomentovat, hlasilo je nekompatibilitu dat typu rc = Byzance::_client->subscribe(deviceTopic, MQTT::QOS1, &Byzance::mqtt_device_topic);
		if(rc){
			ByzanceLogger::debug("client: subscribe failed (err=%d)\n", rc);
			wait_ms(100);
		}
	} while(rc);

}

#endif /* TARGET_BYZANCE_YODAG2 */
