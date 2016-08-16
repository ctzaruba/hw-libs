#if defined(TARGET_BYZANCE_WRLSKITG2) ||  defined(TARGET_BYZANCE_BUSKITG2)

#include "ByzanceCore.h"
#include "Byzance_DEVICEG2.h"
#include "ByzanceDebug.h"
#include "ByzanceMacros.h"

#include "support_functions.h"

#include "ProtocolDefinitions.h"
#include "SerialProtocol.h"
#include "WirelessProtocol.h"
#include "Protocol.h"
#include "CommunicationInterface.h"

/*
 * CALLBACK FUNCTIONS
 */
#include "DeviceG2Commands.h"
#include "DeviceG2Settings.h"
#include "DeviceG2Info.h"

extern DigitalOut		ledRed;
extern DigitalOut		ledGreen;
extern DigitalOut		ledSys;

Thread					*Byzance::_ledSysThread;
Thread					*Byzance::_communicationThread;
PwmOut					*Byzance::_ledSys;
uint8_t					Byzance::_sysLedSpeed = 5;
char                    *Byzance::_fullID;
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

/*
 * TODO: přidat dokumentaci :)
 */
Byzance_Err_TypeDef Byzance::connect() {

	Byzance::_ledSysThread = new Thread(&Byzance::led_sys_thread, NULL, osPriorityLow, 1024);
  
#if defined(TARGET_BYZANCE_BUSKITG2)
	ByzanceLogger::debug("BUSKITG2 connect start.\n");
#elif defined(TARGET_BYZANCE_WRLSKITG2)
	ByzanceLogger::debug("WRLSKITG2 connect start.\n");
#endif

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

	/*
	TODO: (pro Viktora)
	v tomto miste by se mel zapnout HSE a navesit Data Ready callback
	viz wireless_transmitter projekt v HW-libs

	// 16 MHz XTAL / 4 -> 4 MHz clock
	HAL_RCC_MCOConfig(RCC_MCO, RCC_MCOSOURCE_HSE, RCC_MCO_DIV4);  // WRLSKIT HSE

	wait_ms(100);

	*/

	Byzance::_pBus = new WirelessProtocol(PB_15, PB_14, PB_13, PB_12, PA_3, PB_7, PA_2, PC_13, PA_1, NC, &sMyShortId); // WRLSKIT
	Byzance::_pBus->AttachRxFinished(&BusWrls_CallbackRxFinished);
	Byzance::_pBus->AttachTxFinished(&BusWrls_CallbackTxFinished);
	Byzance::_pBus->AttachRxLongData(&BusWrls_CallbackRxLongData);
	Byzance::_pBus->AttachRxLongPart(&BusWrls_CallbackRxLongPart);
	Byzance::_pBus->AttachOverFlow(&BusWrls_CallbackOverFlow);
	Byzance::_pBus->AttachTxFailed(&BusWrls_CallbackTxFailed);
#endif

    static char full_id[32];
    get_full_id(full_id);
    Byzance::_fullID = full_id;

    ByzanceLogger::info("DEVICE 24B FULL ID\t= %s\n", Byzance::_fullID);

	Byzance::_communicationThread = new Thread(&Byzance::CommunicationStateMachine, NULL, osPriorityHigh, 8192);

	return BYZANCE_OK;

}

// tahle devka se vubec nezavola, nevim proc
void Byzance::led_sys_thread(void const *args) {

	BYZANCE_UNUSED_ARG(args);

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

	BYZANCE_UNUSED_ARG(args);

	while(true){
		Byzance::_pBus->StateMachine();
		Thread::wait(2);
	}
}





void Byzance::digital_output_set_value(const char *name, bool value) {
	uint8_t device_data[MQTT_MAX_PACKET_SIZE];
    char topic_name[MQTT_MAX_TOPIC_SIZE];
    char payload[10];
    uint16_t device_data_len;


    snprintf(topic_name, MQTT_MAX_TOPIC_SIZE, "/digital_out/%s", name);
    payload[0] = value ? '1' : '0';
    payload[1] = '\0';

    convert_mqtt_to_protocol(device_data, &device_data_len, topic_name, strlen(topic_name), payload, 1);

    ByzanceLogger::debug("[digital_output_set_value] topicName=%s (%dB), payload_len=%dB, device_data_len=%dB\n", topic_name, strlen(topic_name), 1, device_data_len);
    Byzance::_pBus->SendData(device_data, device_data_len, SHORT_ID_YODA);
}



void Byzance::analog_output_set_value(const char *name, float value) {
	uint8_t device_data[MQTT_MAX_PACKET_SIZE];
    char topic_name[MQTT_MAX_TOPIC_SIZE];
    char payload[24];
    uint16_t device_data_len;


    snprintf(topic_name, MQTT_MAX_TOPIC_SIZE, "/digital_out/%s", name);
    snprintf(payload, sizeof(payload), "%f", value);

    convert_mqtt_to_protocol(device_data, &device_data_len, topic_name, strlen(topic_name), payload, strlen(payload));

    ByzanceLogger::debug("[analog_output_set_value] topicName=%s (%dB), payload_len=%dB, device_data_len=%dB\n", topic_name, strlen(topic_name), strlen(payload), device_data_len);
    Byzance::_pBus->SendData(device_data, device_data_len, SHORT_ID_YODA);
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
void Byzance::device_incomming_message(char* pcTopicName, uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen){
   	ByzanceLogger::debug("[MQTT] topicName=%s (%dB), pcPayload=%s (%dB)\n", pcTopicName, strlen(pcTopicName), pcPayload, usPayloadLen);

   	/*
   	 * TODO: odstranit bordel na začátku (typu yoda_002600513533510B34353732/device_in/001C00054247430D20363439/)
   	 * protože by sem vůbec neměl přijít
   	 *
   	 * zatím je to takhle na prasáka
   	 */
   	char buffer[128];
   	size_t zbytek = 0;
   	zbytek = (size_t)(strlen(pcTopicName)-40);
   	strncpy(buffer, pcTopicName+40, zbytek);
   	buffer[zbytek] = 0x00;

   	ByzanceLogger::debug("Predavana kokotina: %s (len = %d)\n", buffer, strlen(buffer));

   	if (strncmp(buffer+25, "command_in", 10)==0x00){
   		DeviceG2Commands::parse(buffer, strlen(buffer), pcPayload, usPayloadLen);

   	} else if (strncmp(buffer+25, "settings_in", 11)==0x00){
   		DeviceG2Settings::parse(buffer, strlen(buffer), pcPayload, usPayloadLen);

   	} else if (strncmp(buffer+25, "info_in", 7)==0x00){
   		DeviceG2Info::parse(buffer, strlen(buffer), pcPayload, usPayloadLen);

   	} else {
   		ByzanceLogger::log("*** NOT IMPLEMENTED YET ***");
   	}

}

/**
 * Tato fce se musi zavolat, kdyz Device potrebuje poslat MQTT zpravu (pres Yodu) do brokeru
 *
 *  @param pcTopicName  	koncova cast nazev topicu, Yoda si dam doplni "yoda_XXXXXXX/device_out/XXXXXXXXXX/
 *  						pcTopicName muze byt napr. "HlavniTlacitko"
 *  @pcPayload				payload do MQTT zpravy
 *  @pcPayloadLen			Velikost payloadu v bytech.
 */
void Byzance::device_outcomming_message(char *pcTopicName, uint16_t usTopicLen, char* pcPayload, uint16_t usPayloadLen){
	uint8_t result_data[MQTT_MAX_PACKET_SIZE];
	uint16_t result_data_len;

	/*
	ByzanceLogger::debug("*** pcTopicname = %s, usTopicLen = %d\n", pcTopicName, usTopicLen);
	ByzanceLogger::debug("*** pcPayload = %s, usPayloadLen = %d\n", pcPayload, usPayloadLen);
	*/

	// Prekonvertuji pro protokol.
	convert_mqtt_to_protocol(result_data, &result_data_len, pcTopicName, usTopicLen, pcPayload, usPayloadLen);

	// Necham to odeslat pres protokol.
	Byzance::_pBus->SendData(result_data, result_data_len, SHORT_ID_YODA);
}
#endif











