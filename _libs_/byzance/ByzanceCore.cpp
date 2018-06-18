#include "ByzanceCore.h"
#include "ByzanceClient.h"

REGISTER_DEBUG(core);

// static definitions
std::vector<ByzanceDigitalInputRegistration>                                                     *ByzanceCore::_digitalInputs;
std::vector<ByzanceAnalogInputRegistration>                                                      *ByzanceCore::_analogInputs;
std::vector<ByzanceMessageInputRegistration>                                                     *ByzanceCore::_messageInputs;

/*
 * S touto funkcí si zaregistruju ditigální vstup, který pak bude vidět v Blocku
 */
void ByzanceCore::add_digital_input_registration(ByzanceDigitalInputRegistration *registration) {
	if (ByzanceCore::_digitalInputs == NULL) {
		ByzanceCore::_digitalInputs = new vector<ByzanceDigitalInputRegistration>;
	}
    ByzanceCore::_digitalInputs->push_back(*registration);
}

/*
 * S touto funkcí si zaregistruju analogový vstup, který pak bude vidět v Blocku
 */
void ByzanceCore::add_analog_input_registration(ByzanceAnalogInputRegistration *registration) {
	if (ByzanceCore::_analogInputs == NULL) {
		ByzanceCore::_analogInputs = new vector<ByzanceAnalogInputRegistration>;
	}
    ByzanceCore::_analogInputs->push_back(*registration);
}

/*
 * S touto funkcí si zaregistruju message vstup, který pak bude vidět v Blocku
 */
void ByzanceCore::add_message_input_registration(ByzanceMessageInputRegistration *registration) {
	if (ByzanceCore::_messageInputs == NULL) {
		ByzanceCore::_messageInputs = new vector<ByzanceMessageInputRegistration>;
	}
    ByzanceCore::_messageInputs->push_back(*registration);
}

/*
 * Funkce slouží k odeslání digitální hodnoty
 */
int ByzanceCore::digital_output_set_value(const char *name, bool value) {

	int rc = 0;

	char 				buffer[MQTT_MAX_SINGLE_BUFF];
    message_struct 		msg;

    snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "d_out/%s", name);
	msg.topic = buffer;
	snprintf(buffer, MQTT_MAX_PAYLOAD_SIZE, (value ? "1" : "0"));
	msg.payload = buffer;

	rc = ByzanceClient::send_message(&msg);

	return rc;

}

/*
 * Funkce slouží k odeslání analogové hodnoty z Yody do Homera (Blocka)
 */
int ByzanceCore::analog_output_set_value(const char *name, float value) {

	int rc = 0;

	char 				buffer[MQTT_MAX_SINGLE_BUFF];
    message_struct 		msg;

    snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "a_out/%s", name);
	msg.topic = buffer;
	snprintf(buffer, MQTT_MAX_PAYLOAD_SIZE, "%f", value);
	msg.payload = buffer;

	rc = ByzanceClient::send_message(&msg);

	return rc;

}

/*
 * Funkce slouží k odeslání message z Yody do Homera (Blocka)
 */
int ByzanceCore::message_output_set_value(const char *name, ByzanceSerializer* serializer) {

	int rc = 0;

	// message validation failed
	if(serializer->validate()){
		__ERROR("serialization failed\n");
		return -1;
	}

	char 				buffer[MQTT_MAX_SINGLE_BUFF];
	message_struct 		msg;
	snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "m_out/%s", name);
	msg.topic = buffer;
	msg.payload.assign(serializer->getValue(), serializer->getValueLen());

	rc = ByzanceClient::send_message(&msg);

	BYZANCE_UNUSED_ARG(serializer);

	return rc;
}

void ByzanceCore::catastropic_failure(int code){

	error("catastrophic failure; code = %d\n", code);
}
