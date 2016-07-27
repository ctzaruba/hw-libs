#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)

#include "ByzanceCore.h"
#include "Byzance_PADAWANG2.h"
#include "ByzanceDebug.h"
#include "ByzanceMacros.h"

#include "ProtocolDefinitions.h"
#include "SerialProtocol.h"
#include "Protocol.h"


Thread					*Byzance::_ledSysThread;
Thread					*Byzance::_communicationThread;
PwmOut					*Byzance::_ledSys;
uint8_t					Byzance::_sysLedSpeed = 5;
uint16_t 				usMyShortId = SHORT_ID_BROADCAST;	// Device short ID

#elif defined(TARGET_BYZANCE_BUSKITG2)
	#pragma message("TARGET_BYZANCE_BUSKITG2")
	SerialProtocol 		*Byzance::_pBus1;
	DigitalIn			bus_de(PB_7);					// BUS_DIR a BUS_DE piny jsou spojeny, aby se neovlivnovaly, je jeden v High Z
#elif defined(TARGET_BYZANCE_WRLSKITG2)
	#pragma message("TARGET_BYZANCE_WRLSKITG2")
	WirelessProtocol	Wrls(PB_15, PB_14, PB_13, PB_12, PA_3, PB_7, PA_2, PC_13, PA_1, NC, &usShortIdRx); // WRLSKIT
#else
	#error "Unknown target."
#endif




/**
 * State machine cele komunikace.
 * Vlakno je volano podle volby cekaci doby Thread::wait(50);, po vetsinu casu vlakno spi.
 * https://developer.mbed.org/questions/4632/Keeping-a-thread-object-alive-without-sp/
 */
void Byzance::CommunicationStateMachine(void const *args){
	while(true){
		Byzance::_pBus1->StateMachine();
		//FIXME odkomentovat Wrls.StateMachine();
		//ByzanceLogger::debug("State machine is running\n");
		Thread::wait(100);
	}
}



Byzance_Err_TypeDef Byzance::connect() {

	Byzance::_ledSysThread = new Thread(&Byzance::led_sys_thread, NULL, osPriorityLow, 256);
  
    ByzanceLogger::debug("Byzance device init\n");

    // Protocol
	Byzance::_pBus1 = new SerialProtocol1(PA_2, PA_3, 115200, PA_1, &usMyShortId);	// Pozor, ze BUS_DIR (PA_1) a BUS_DE (PB_7) jsou spojene na buskitu.
	Byzance::_communicationThread = new Thread(&Byzance::CommunicationStateMachine, NULL, osPriorityHigh, 4096);


	return BYZANCE_OK;

}

void Byzance::led_sys_thread(void const *args) {
    BYZANCE_UNUSED_ARG(args);
    Byzance::_ledSys->period(0.005f);
	while(true) {
		for(float p = 0.0f; p < 1.0f; p += 0.05f) {
			*Byzance::_ledSys = p;
			Thread::wait(Byzance::_sysLedSpeed*10);
		}
		for(float p = 1.0f; p > 0.0f; p -= 0.05f) {
			*Byzance::_ledSys = p;
			Thread::wait(Byzance::_sysLedSpeed*10);
		}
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
