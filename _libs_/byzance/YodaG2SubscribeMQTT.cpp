#if defined(TARGET_BYZANCE_YODAG2)

#include "YodaG2SubscribeMQTT.h"

void YodaG2SubscribeMQTT::subscribe(){

	int rc;

	 /*
	 * Subscribe to DIGITAL subtopic
	 */
	static char digitalInTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(digitalInTopic, sizeof(digitalInTopic), "yoda_%s/digital_in/+", Byzance::_fullID);
	ByzanceLogger::debug("Going subscribe topic %s\n", digitalInTopic);
	if ((rc = Byzance::_client->subscribe(digitalInTopic, MQTT::QOS1, &Byzance::mqtt_digital_inputs_message_arrived)) != 0){
		ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
		//return BYZANCE_MQTT_SUBSCRIBE_ERROR;
	}

	/*
	 * Subscribe to ANALOG subtopic
	 */
	static char analogInTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(analogInTopic, sizeof(analogInTopic), "yoda_%s/analog_in/+", Byzance::_fullID);
	ByzanceLogger::debug("Going subscribe topic %s\n", analogInTopic);
	if ((rc = Byzance::_client->subscribe(analogInTopic, MQTT::QOS1, &Byzance::mqtt_analog_inputs_message_arrived)) != 0){
		ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
		//return BYZANCE_MQTT_SUBSCRIBE_ERROR;
	}

	/*
	 * Subscribe to MESSAGE subtopic
	 */
	static char messageInTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(messageInTopic, sizeof(messageInTopic), "yoda_%s/message_in/+", Byzance::_fullID);
	ByzanceLogger::debug("Going subscribe topic %s\n", messageInTopic);
	if ((rc = Byzance::_client->subscribe(messageInTopic, MQTT::QOS1, &Byzance::mqtt_message_inputs_message_arrived)) != 0){
		ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
		//return BYZANCE_MQTT_SUBSCRIBE_ERROR;
	}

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
	ByzanceLogger::debug("Going subscribe topic %s\n", commandTopic);
	if ((rc = Byzance::_client->subscribe(commandTopic, MQTT::QOS1, &Byzance::mqtt_packet_process)) != 0){
		ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
		//return BYZANCE_MQTT_SUBSCRIBE_ERROR;
	}

	/*
	 * Subscribe to SETTINGS subtopic
	 */
	static char settingsTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(settingsTopic, sizeof(settingsTopic), "yoda_%s/settings_in/+", Byzance::_fullID);
	ByzanceLogger::debug("Going subscribe topic %s\n", settingsTopic);
	if ((rc = Byzance::_client->subscribe(settingsTopic, MQTT::QOS1, &Byzance::mqtt_packet_process)) != 0){
		ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
		//return BYZANCE_MQTT_SUBSCRIBE_ERROR;
	}

	/*
	 * Subscribe to INFO subtopic
	 */
	static char infoTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(infoTopic, sizeof(infoTopic), "yoda_%s/info_in/+", Byzance::_fullID);
	ByzanceLogger::debug("Going subscribe topic %s\n", infoTopic);
	if ((rc = Byzance::_client->subscribe(infoTopic, MQTT::QOS1, &Byzance::mqtt_packet_process)) != 0){
		ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
		//return BYZANCE_MQTT_SUBSCRIBE_ERROR;
	}

	/*
	 * Subscribe to DEBUG subtopic
	 */
	static char debugTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(debugTopic, sizeof(debugTopic), "yoda_%s/debug_in/#", Byzance::_fullID);
	ByzanceLogger::debug("Going subscribe topic %s\n", debugTopic);
	if ((rc = Byzance::_client->subscribe(debugTopic, MQTT::QOS1, &Byzance::mqtt_debug_arrived)) != 0){
		ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
		//return BYZANCE_MQTT_SUBSCRIBE_ERROR;
	}

	/*
	 * Subscribe to DEVICE subtopic
	 */
	static char deviceTopic[MQTT_MAX_TOPIC_SIZE];
	snprintf(deviceTopic, sizeof(deviceTopic), "yoda_%s/device_in/#", Byzance::_fullID);
	ByzanceLogger::debug("Going subscribe topic %s\n", deviceTopic);
	if ((rc = Byzance::_client->subscribe(deviceTopic, MQTT::QOS1, &Byzance::mqtt_device_topic)) != 0){
		ByzanceLogger::debug("rc from MQTT subscribe is %d\n", rc);
		//return BYZANCE_MQTT_SUBSCRIBE_ERROR;
	}

	ByzanceLogger::info("Subscribed to all topics\n");

}

#endif /* TARGET_BYZANCE_YODAG2 */
