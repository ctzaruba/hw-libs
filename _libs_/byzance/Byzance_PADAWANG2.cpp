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
uint16_t 				usMyShortId = SHORT_ID_BROADCAST;	// Device short ID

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
	Byzance::_pBus = new SerialProtocol(PA_2, PA_3, 115200, PA_1, &usMyShortId);	// Pozor, ze BUS_DIR (PA_1) a BUS_DE (PB_7) jsou spojene na buskitu.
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
		//ByzanceLogger::debug("State machine ready x.\n");
		Thread::wait(2);
	}
}



void Byzance::digital_output_set_value(const char *name, bool value) {
	// not implemented yet
}



void Byzance::analog_output_set_value(const char *name, float value) {
	// not implemented yet
}

void Byzance::message_output_set_value(const char *name, ByzanceSerializer* serializer) {
	// not implemented yet
}

#endif
