#if defined(TARGET_BYZANCE_YODAG2)

#include "ESP8266.h"

/*
 * Threads
 */
Thread *ESP8266::_thread_communication;

void ESP8266::init(int baud){
	// vlákno zatím vždy využilo max XXXX bytů
	// dostane přiděleny XX KiB
	// todo: pořešit priority vláken
	ESP8266::_thread_communication	= new Thread(osPriorityLow, 1024);
}

void ESP8266::run(){
	ESP8266::_thread_communication->start(&ESP8266::thread_communication);
}

void ESP8266::stop() {
	ESP8266::_thread_communication->terminate();
}

void ESP8266::thread_communication() {

	while(true){
		ByzanceLogger::debug("wifi: running\n");
		wait_ms(1000);
	}
}

uint32_t ESP8266::get_stack_size(void) {
	return _thread_communication->stack_size();
}

uint32_t ESP8266::get_free_stack(void) {
	return _thread_communication->free_stack();
}

uint32_t ESP8266::get_used_stack(void) {
	return _thread_communication->used_stack();
}

uint32_t ESP8266::get_max_stack(void) {
	return _thread_communication->max_stack();
}

#endif
