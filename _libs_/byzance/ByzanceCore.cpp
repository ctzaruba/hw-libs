#include "ByzanceCore.h"
#include "Sender.h"
#include "ByzanceClient.h"

// static definitions
std::vector<ByzanceDigitalInputRegistration>                                                     *ByzanceCore::_digitalInputs;
std::vector<ByzanceAnalogInputRegistration>                                                      *ByzanceCore::_analogInputs;
std::vector<ByzanceMessageInputRegistration>                                                     *ByzanceCore::_messageInputs;

Callback<void(void)>	ByzanceCore::_restart_follows_callback;

#define MAX_HOOK_YODAG2	11153959
#define MAX_HOOK_DEVICE 1758912

#if defined(TARGET_BYZANCE_YODAG2) || \
    defined (TARGET_BYZANCE_YODAG3E)
#define MAX_HOOK MAX_HOOK_YODAG2
#elif defined(TARGET_BYZANCE_WRLSKITG2) || \
      defined(TARGET_BYZANCE_BUSKITG2)
#define MAX_HOOK MAX_HOOK_DEVICE
#endif

Ticker		ByzanceCore::_ticker;
uint32_t	hook_cnt;
uint8_t 	ByzanceCore::cpu_load = 0;

uint32_t	ByzanceCore::uptime = 0;

state_new	ByzanceCore::state;

bool		ByzanceCore::restart_pending = 0;

time_t 		ByzanceCore::restart_sec = 0;

void ByzanceCore::hook_attach(void){
	Thread::attach_idle_hook(&ByzanceCore::idle_hook);
}

void ByzanceCore::ticker_init(void){
	ByzanceCore::_ticker.attach(&ByzanceCore::ticker_call, 1.0);
}

// is called every second
void ByzanceCore::ticker_call(void){

	if(hook_cnt>MAX_HOOK){
		hook_cnt=MAX_HOOK;
	}

	cpu_load = (uint8_t)((hook_cnt*100)/MAX_HOOK);
	cpu_load=100-cpu_load;

	//BYZANCE_ERROR("hook_cnt = %8u, load=%3d\n", hook_cnt, cpu_load);
	hook_cnt = 0;

	uptime++;

	if(restart_pending){

		restart_sec--;

		if(restart_sec){
			CORE_WARNING("core: restart will follow in %d sec\n", restart_sec);
		} else {

			// notify user that restart will follow
			if(_restart_follows_callback){
				_restart_follows_callback.call();
			}

			// in callback user could increment restart time
			// check again if happened so or restart should follow
			if(!restart_sec){
				CORE_WARNING("core: restarting right now\n");
				// wait to write previous warning
				Thread::wait(10);
				HAL_NVIC_SystemReset();
			} else {
				CORE_WARNING("core: restart time has been incremented to %d sec\n", restart_sec);
			}
		}
	}
}

void ByzanceCore::idle_hook(void){
	hook_cnt++;
}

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

	#if defined(TARGET_BYZANCE_YODAG2) || \
		defined(TARGET_BYZANCE_YODAG3E)
		ByzanceClient::send_message(DEVTYPE_YODA, &msg);
	#elif	defined(TARGET_BYZANCE_BUSKITG2) || \
			defined(TARGET_BYZANCE_WRLSKITG2)
		ByzanceCore::_sender->send_msg(&msg);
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
	#if defined(TARGET_BYZANCE_YODAG2) || \
		defined(TARGET_BYZANCE_YODAG3E)
		ByzanceClient::send_message(DEVTYPE_YODA, &msg);
	#elif	defined(TARGET_BYZANCE_BUSKITG2) || \
			defined(TARGET_BYZANCE_WRLSKITG2)
		ByzanceCore::_sender->send_msg(&msg);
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

	#if defined(TARGET_BYZANCE_YODAG2) || \
		defined(TARGET_BYZANCE_YODAG3E)
		ByzanceClient::send_message(DEVTYPE_YODA, &msg);
	#elif	defined(TARGET_BYZANCE_BUSKITG2) || \
			defined(TARGET_BYZANCE_WRLSKITG2)
		ByzanceCore::_sender->send_msg(&msg);
	#else
		#error "Unknown target in ByzanceCore.cpp"
	#endif

	BYZANCE_UNUSED_ARG(serializer);
}

void ByzanceCore::catastropic_failure(){

	// do while(true)
	// MCU will be reset by Watchdog after a while
	while(1){
		// LOG > ERROR
		CORE_LOG("core: catastrophic failure\n");
		Thread::wait(1000);
	}
}

time_t ByzanceCore::restart(time_t sec){

	if(!restart_pending){
		CORE_WARNING("core: restart will follow in %d sec\n", sec);
		restart_pending = true;
	}

	// if requested timeout is bigger than current timeout, its updated to the bigger one
	if(sec>restart_sec){
		CORE_WARNING("core: restart timeout was updated from %d to %d sec\n", restart_sec, sec);
		restart_sec = sec;
	} else {
		CORE_WARNING("core: restart timeout is already set to %d sec\n", restart_sec);
	}

	return restart_sec;
}

void ByzanceCore::attach_restart_follows(void (*function)(void)) {
	ByzanceCore::_restart_follows_callback = callback(function);
}
