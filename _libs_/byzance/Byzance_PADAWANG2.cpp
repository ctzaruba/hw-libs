#if defined(TARGET_BYZANCE_WRLSKITG2) ||  defined(TARGET_BYZANCE_BUSKITG2)

#include "ByzanceCore.h"
#include "Byzance_PADAWANG2.h"
#include "ByzanceDebug.h"
#include "ByzanceMacros.h"

#include "ProtocolDefinitions.h"
#include "SerialProtocol.h"
#include "Protocol.h"
#include "CommunicationInterface.h"

extern DigitalOut		ledRed;
extern DigitalOut		ledGreen;
extern DigitalOut		ledSys;

Thread					*Byzance::_ledSysThread;
Thread					*Byzance::_communicationThread;
PwmOut					*Byzance::_ledSys;
uint8_t					Byzance::_sysLedSpeed = 5;
int16_t 				sMyShortId = SHORT_ID_DEV_DEF;	// Device short ID

#if defined(TARGET_BYZANCE_BUSKITG2)
	#pragma message("TARGET_BYZANCE_BUSKITG2")
	SerialProtocol 		*Byzance::_pBus;
	DigitalIn			bus_de(PB_7);					// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z
#elif defined(TARGET_BYZANCE_WRLSKITG2)
	#pragma message("TARGET_BYZANCE_WRLSKITG2")
	WirelessProtocol	*Byzance::_pBus;
#else
	#error "Unknown target."
#endif








Byzance_Err_TypeDef Byzance::connect() {

	Byzance::_ledSysThread = new Thread(&Byzance::led_sys_thread, NULL, osPriorityLow, 1024);
  
    ByzanceLogger::debug("byzance device connect start.\n");

    // Protocol
#if defined(TARGET_BYZANCE_BUSKITG2)
	Byzance::_pBus = new SerialProtocol(PA_2, PA_3, 115200, PA_1, &sMyShortId);	// Pozor, ze BUS_DIR (PA_1) a BUS_DE (PB_7) jsou spojene na buskitu.
	Byzance::_pBus->AttachRxFinished(&BusRs485_CallbackRxFinished);
	Byzance::_pBus->AttachTxFinished(&BusRs485_CallbackTxFinished);
	Byzance::_pBus->AttachRxLongData(&BusRs485_CallbackRxLongData);
	Byzance::_pBus->AttachRxLongPart(&BusRs485_CallbackRxLongPart);
	Byzance::_pBus->AttachOverFlow(&BusRs485_CallbackOverFlow);
	Byzance::_pBus->AttachTxFailed(&BusRs485_CallbackTxFailed);

#elif defined(TARGET_BYZANCE_WRLSKITG2)
	Byzance::_pBus = new WirelessProtocol(PB_15, PB_14, PB_13, PB_12, PA_3, PB_7, PA_2, PC_13, PA_1, NC, &usShortIdRx); // WRLSKIT
#error navazat callbycky pro wrls
#endif



	Byzance::_communicationThread = new Thread(&Byzance::CommunicationStateMachine, NULL, osPriorityHigh, 4096);
	return BYZANCE_OK;

}

// tahle devka se vubec nezavola, nevim proc
void Byzance::led_sys_thread(void const *args) {
	while(true){
		ledRed = !ledRed;
		Thread::wait(100);
	}
}



/**
 * State machine cele komunikace.
 * Vlakno je volano podle volby cekaci doby Thread::wait(50);, po vetsinu casu vlakno spi.
 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
 */
void Byzance::CommunicationStateMachine(void const *args){
	while(true){
		Byzance::_pBus->StateMachine();
		Thread::wait(2);
	}
}



void Byzance::digital_output_set_value(const char *name, bool value) {
	uint8_t device_data[MQTT_MAX_PACKET_SIZE];
    char topicName[MQTT_MAX_TOPIC_SIZE];
    char payload[10];
	uint16_t usTopicLen, usPayloadLen;

    snprintf(topicName, sizeof(topicName), "/digital_out/%s", name);
    payload[0] = value ? '1' : '0';
    payload[1] = '\0';

    usTopicLen = strlen(topicName);
    device_data[0] = (uint8_t) ((usTopicLen >> 8) & 0xFF);   // MSB
    device_data[1] = (uint8_t) ((usTopicLen >> 0) & 0xFF);   // LSB

    usPayloadLen = strlen(payload);
    device_data[2] = (uint8_t) ((usPayloadLen >> 8) & 0xFF);   // MSB
    device_data[3] = (uint8_t) ((usPayloadLen >> 0) & 0xFF);   // LSB

    memcpy(device_data + 4, topicName, usTopicLen);
    device_data[4 + usTopicLen] = '\0';	// Ukoncim topicName.
    memcpy(device_data + 4 + usTopicLen + 1, payload, usPayloadLen);	// +1 za vlozeny '\0' mezi topicName a payload

    ByzanceLogger::debug("topicName=%dB, payload=%dB\n", usTopicLen, usPayloadLen);
    Byzance::_pBus->SendData(device_data, 4 + usTopicLen + usPayloadLen + 1, SHORT_ID_YODA);
}



void Byzance::analog_output_set_value(const char *name, float value) {
	// not implemented yet
}

void Byzance::message_output_set_value(const char *name, ByzanceSerializer* serializer) {
	// not implemented yet
}






/**
 * Do tohoto callbacku skoci program, pokud prisla zprava z Yody do Device a je treba ji zde zpracovat.
 *
 * @param
 * @param
 */
void Byzance::device_incomming_message(char* pcTopicName, uint16_t usTopicNameLen, char* pcPayload, uint16_t usPayloadLen){
   	ByzanceLogger::debug("[MQTT] topicName=%s (%dB), pcPayload=%s (%dB)\n", pcTopicName, usTopicNameLen, pcPayload, usPayloadLen);
 	ByzanceLogger::debug("Martin zpracuje..\n");
}

/**
 * Tato fce se musi zavolat, kdyz Device potrebuje poslat MQTT zpravu (pres Yodu) do brokeru
 *
 *  @param pcTopicName  	koncova cast nazev topicu, Yoda si dam doplni "yoda_XXXXXXX/device_out/XXXXXXXXXX/
 *  						pcTopicName muze byt napr. "HlavniTlacitko"
 *  @pcPayload				payload do MQQT zpravy
 *  @pcPayloadLen			Velikost payloadu v bytech.
 */
void Byzance::device_outcomming_message(const char *pcTopicName, char* pcPayload, uint16_t usPayloadLen){
	uint16_t usTopicLen;
	uint8_t device_data[MQTT_MAX_PACKET_SIZE];

	ByzanceLogger::debug("[MQTT] pcTopicName=%s (%dB), pcPayload=%s (%d)\n", pcTopicName, strlen(pcTopicName), pcPayload, usPayloadLen);

	/*
	 * Do device data se uloží
	 * 1. a 2. byte = délka topicu
	 * 3. a 4. byte = délka payloadu
	 * ostatní byty = za sebou topic name, ukoncovaci znak a pak payload
	 */
	usTopicLen = strlen(pcTopicName);
	uint32_t device_data_length = 4 + usTopicLen + usPayloadLen + 1;	// +1 za vlozeny '\0' mezi topicName a payload

	// Pripravim si delky jednotlivych casti.
	device_data[0] = (uint8_t) ((usTopicLen >> 8) & 0xFF);   // MSB
	device_data[1] = (uint8_t) ((usTopicLen >> 0) & 0xFF);   // LSB
	device_data[2] = (uint8_t) ((usPayloadLen >> 8) & 0xFF);   // MSB
	device_data[3] = (uint8_t) ((usPayloadLen >> 0) & 0xFF);   // LSB


	memcpy(device_data + 4, pcTopicName, usTopicLen);
	device_data[4 + usTopicLen] = '\0';	// Pridam si ukoncovaci znak.
	memcpy(device_data + 4 + usTopicLen + 1, pcPayload, usPayloadLen);	// +1 za vlozeny '\0' mezi topicName a payload

	Byzance::_pBus->SendData(device_data, device_data_length, SHORT_ID_YODA);
}
#endif











