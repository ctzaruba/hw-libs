#include "ByzanceCore.h"

#include "ByzanceDebug.h"
#include "ByzanceAnalogInputRegistration.h"
#include "ByzanceDigitalInputRegistration.h"
#include "ByzanceMessageInputRegistration.h"

#include "ByzanceSerializer.h"
#include "ByzanceParser.h"
#include "ByzanceMacros.h"

#include "ByzanceConfig.h"

#include "MqttBuffer.h"
#include "ByzanceClient.h"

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
void ByzanceCore::digital_output_set_value(const char *name, bool value) {
    char 				buffer[MQTT_MAX_SINGLE_BUFF];
    message_struct 		msg;

    snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "digital_out/%s", name);
	msg.topic = buffer;
	snprintf(buffer, MQTT_MAX_PAYLOAD_SIZE, (value ? "1" : "0"));
	msg.payload = buffer;

	#if defined(TARGET_BYZANCE_YODAG2)
		ByzanceClient::send_yoda_message(msg);
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		// TODO: Viktor: tady se odchozí zpráva pošle přes protokol
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		// TODO: Viktor: tady se odchozí zpráva pošle přes protokol
	#else
		#error "Unknown target in ByzanceCore.cpp"
	#endif

}

/*
 * Funkce slouží k odeslání analogové hodnoty z Yody do Homera (Blocka)
 */
void ByzanceCore::analog_output_set_value(const char *name, float value) {
    char 				buffer[MQTT_MAX_SINGLE_BUFF];
    message_struct 		msg;

    snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "analog_out/%s", name);
	msg.topic = buffer;
	snprintf(buffer, MQTT_MAX_PAYLOAD_SIZE, "%f", value);
	msg.payload = buffer;
	#if defined(TARGET_BYZANCE_YODAG2)
		ByzanceClient::send_yoda_message(msg);
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		// TODO: Viktor: tady se odchozí zpráva pošle přes protokol
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		// TODO: Viktor: tady se odchozí zpráva pošle přes protokol
	#else
		#error "Unknown target in ByzanceCore.cpp"
	#endif
}

/*
 * Funkce slouží k odeslání message z Yody do Homera (Blocka)
 */
void ByzanceCore::message_output_set_value(const char *name, ByzanceSerializer* serializer) {
	char 				buffer[MQTT_MAX_SINGLE_BUFF];
	message_struct 		msg;
	snprintf(buffer, MQTT_MAX_TOPIC_SIZE, "message_out/%s", name);
	msg.topic = buffer;
	msg.payload.assign(serializer->getValue(), serializer->getValueLen());

	#if defined(TARGET_BYZANCE_YODAG2)
		ByzanceClient::send_yoda_message(msg);
	#elif defined(TARGET_BYZANCE_BUSKITG2)
		// TODO: Viktor: tady se odchozí zpráva pošle přes protokol
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		// TODO: Viktor: tady se odchozí zpráva pošle přes protokol
	#else
		#error "Unknown target in ByzanceCore.cpp"
	#endif

	BYZANCE_UNUSED_ARG(serializer);
}
