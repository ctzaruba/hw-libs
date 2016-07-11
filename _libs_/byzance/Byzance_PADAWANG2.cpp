#if defined(TARGET_BYZANCE_WRLSKITG2) || defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) || defined(TARGET_BYZANCE_BUSKITG2) || defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)

#include "ByzanceCore.h"
#include "Byzance_PADAWANG2.h"
#include "ByzanceDebug.h"
#include "ByzanceMacros.h"

//Thread	*Byzance::_ledSysThread;
PwmOut	*Byzance::_ledSys;
uint8_t	Byzance::_sysLedSpeed = 5;

Byzance_Err_TypeDef Byzance::connect() {

	Byzance::_sysLedSpeed = 1;

	//Byzance::_ledSysThread = new Thread(&Byzance::ledSysThread, NULL, osPriorityLow, 1024);
  
  // not implemented yet :)

	return BYZANCE_OK;

}

void Byzance::ledSysThread(void const *args) {
    BYZANCE_UNUSED_ARG(args);
    Byzance::_ledSys->period(0.005f);
	while(true) {
		for(float p = 0.0f; p < 1.0f; p += 0.05f) {
			*Byzance::_ledSys = p;
			//Thread::wait(Byzance::_sysLedSpeed*10);
		}
		for(float p = 1.0f; p > 0.0f; p -= 0.05f) {
			*Byzance::_ledSys = p;
			//Thread::wait(Byzance::_sysLedSpeed*10);
		}
	}
}

void Byzance::digitalOutputSetValue(const char *name, bool value) {
	// not implemented yet
}



void Byzance::analogOutputSetValue(const char *name, float value) {
	// not implemented yet
}

void Byzance::messageOutputSetValue(const char *name, ByzanceSerializer* serializer) {
	// not implemented yet
}

#endif
