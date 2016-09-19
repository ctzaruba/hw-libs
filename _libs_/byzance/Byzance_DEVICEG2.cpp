#if defined(TARGET_BYZANCE_WRLSKITG2) ||  defined(TARGET_BYZANCE_BUSKITG2)

#include "Byzance_DEVICEG2.h"

/*
 * TODO: tyhle externy jsou prasečina
 * počítá se totiž s tím, že je má uživatel automaticky inicializované
 * což vůbec nemusí mít...
 */
extern DigitalOut		ledRed;
extern DigitalOut		ledGreen;
extern DigitalOut		ledSys;

#define ENABLE_LED_SYS1	1

char		*ByzanceCore::_fullID;

Sender		*ByzanceCore::_sender;
IntMem		*Byzance::_int_mem;

Thread		*Byzance::_thread_byzance;

/*
 * Led SYS
 */
PwmOut		*ByzanceCore::_ledSys;
uint8_t		ByzanceCore::_led_sys_speed = 5;
float		ByzanceCore::_led_sys_intensity;
bool		ByzanceCore::_led_sys_direction;

void Byzance::init() {
	/*
	 * Console
	 */
	#if defined(TARGET_BYZANCE_BUSKITG2)
		ByzanceLogger::debug("BUSKITG2 Byzance init.\n");
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
		ByzanceLogger::debug("WRLSKITG2 Byzance init.\n");
	#endif

	/*
	 * SYS LED
	 */
	ByzanceCore::_ledSys = new PwmOut(LED_SYS);
	ByzanceCore::_led_sys_speed = 5;

	/*
	 * FULL ID
	 */
	static char full_id[32];
	get_full_id(full_id);
	ByzanceCore::_fullID = full_id;
	ByzanceLogger::info("DEVICE 24B FULL ID\t= %s\n", ByzanceCore::_fullID);



	/*
	 * Init interni flash pameti
	 */
	Byzance::_int_mem->init();

	/*
	 * Init workeru
	 */
	ByzanceWorker::init(Byzance::_int_mem, ByzanceCore::_sender);

	Byzance::_thread_byzance = new Thread(osPriorityNormal, 6144);
	Byzance::_thread_byzance->start(&Byzance::thread_byzance);

}

/*
 * TODO: přidat dokumentaci :)
 */
Byzance_Err_TypeDef Byzance::connect() {

	#if defined(TARGET_BYZANCE_BUSKITG2)
	ByzanceLogger::debug("BUSKITG2 connect start.\n");
	#elif defined(TARGET_BYZANCE_WRLSKITG2)
	ByzanceLogger::debug("WRLSKITG2 connect start.\n");
	#endif

	/*
	 * KOMUNIKACNI PROTOCOL
	 */
	ByzanceCore::_sender = new Sender(NULL);
	ByzanceCore::_sender->attach_int_mem(_int_mem);

	ByzanceCore::_sender->attach_byzance_callback_rx_finished(callback_rx_finished);
	ByzanceCore::_sender->attach_byzance_callback_tx_finished(callback_tx_finished);
	ByzanceCore::_sender->attach_byzance_callback_tx_long_data(callback_rx_long_data);
	ByzanceCore::_sender->attach_byzance_callback_tx_long_part(callback_rx_long_part);
	ByzanceCore::_sender->attach_byzance_callback_overflow(callback_overflow);
	ByzanceCore::_sender->attach_byzance_callback_tx_failed(callback_tx_failed);

	ByzanceCore::_sender->attach_sender_callback_connection_change(&Byzance::callback_connection_change);
	ByzanceCore::_sender->attach_sender_callback_binary_transfered(&Byzance::callback_binary_transfered);

	ByzanceCore::_sender->init();

	return BYZANCE_OK;

}

Byzance_Err_TypeDef Byzance::disconnect(){

	return BYZANCE_OK;
}

void Byzance::thread_byzance() {
	static uint32_t			buffer_filled;
	static message_struct	msg;
	static uint8_t			cntr;

	ByzanceCore::_ledSys->period(0.005f);

	// ledka bliká pomalu
	ByzanceCore::_led_sys_speed = 5;


	while(true) {
		// Zarizeni odpojeno.
		if(ByzanceCore::_sender->is_connected() == SHORT_ID_DEV_DEF){
			ByzanceCore::_led_sys_speed = 5;		// ledka bliká pomalu
		// Yoda umyslne odmitl toto zarizeni enumerovat.
		}else if(ByzanceCore::_sender->is_connected() == SHORT_ID_DEV_DISABLE){
			ByzanceCore::_led_sys_speed = 10;		// ledka bliká ultra pomalu
			ledGreen = !ledGreen;
		// Enumerace normalne probehla.
		} else{
			ByzanceCore::_led_sys_speed = 1;		// ledka bliká rychle

			// vynda se zprava z Viktoroveho protokolu
			// posle se workeru
			// worker uz odpovi uvnitr

			// Postupne vyndavani dat prenesenych protokolem z Yody do Device.
			// Muze se stat, ze nevyctu vsechny msg (MQTT_BUFFER_OK) najednou, ptz buffer bude busy. Pak to vyctu v dalsim behu.
			cntr = 0;
			do{
				if(ByzanceCore::_sender->recieved_buffer()->size(&buffer_filled) == MQTT_BUFFER_OK){
					// Vyndam zpravu a predam ji.
					if(buffer_filled != 0){
						BUSDBG_CB("[thread_byzance] pick_up_message #%d, send to worker\n", cntr);
						ByzanceCore::_sender->recieved_buffer()->pick_up_message(&msg);

						ByzanceWorker::process(&msg);
					}
				}
				cntr++;
			}while((buffer_filled != 0) && (cntr < MQTT_BUFFER_CAPACITY));
		}

		// direction UP
		if(ByzanceCore::_led_sys_direction){
			ByzanceCore::_led_sys_intensity+=0.05f;
			if(ByzanceCore::_led_sys_intensity>0.90f){
				ByzanceCore::_led_sys_direction = 0;
			}
		}

		// direction DOWN
		else
		{
			ByzanceCore::_led_sys_intensity-=0.05f;
			if(ByzanceCore::_led_sys_intensity<0.1f){
				ByzanceCore::_led_sys_direction = 1;
			}
		}

		*ByzanceCore::_ledSys = ByzanceCore::_led_sys_intensity;
		Thread::wait(ByzanceCore::_led_sys_speed*10);

		/*
		 * SYSTEM LED
		 */
		/*
		for(float p = 0.0f; p < 1.0f; p += 0.05f) {
			*ByzanceCore::_ledSys = p;
			Thread::wait(Byzance::_sysLedSpeed*10);
		}
		for(float p = 1.0f; p > 0.0f; p -= 0.05f) {
			*ByzanceCore::_ledSys = p;
			Thread::wait(Byzance::_sysLedSpeed*10);
		}
		*/
	}
}

void Byzance::callback_rx_finished(void){
	BUSDBG_CB((const char*)"***** bus_callback_rx_finished - ALL RECEIVED /VF/.\n");

	/*BUSDBG_CB((const char*)"[Byzance::callback_rx_finished] data_len=%03dB, src short_id=%d ,src full_id=%s\n", _pBus->get_rx_data_len(), _pBus->get_src_short_id(), _pBus->get_dev_list()->get_full_id(_pBus->get_src_short_id()));

	BUSDBG_CB((const char*)"Vypis dat po bytech:\n");
	for(uint16_t i = 0; i < _pBus->get_rx_data_len(); i++){
		BUSDBG_CB((const char*)"%c,", _pBus->get_rx_data()[i]);
	}
	BUSDBG_CB((const char*)"%\n");

	// Zavolam si obsluhu MQTT a predam od device prijata data.
	Byzance::device_incomming_message(_pBus->get_dev_list()->get_full_id(_pBus->get_src_short_id()), _pBus->get_rx_data());

	// Smazu flag, tzn. data jsem si vyzvedl.
	_pBus->clear_rx_flag();*/
}

void Byzance::callback_tx_finished(void){
	BUSDBG_CB((const char*)"***** bus_callback_tx_finished - ALL SEND.\n");
}

void Byzance::callback_rx_long_data(void){
	BUSDBG_CB((const char*)"***** bus_callback_rx_long_data\n");
}

void Byzance::callback_rx_long_part(void){
	/*BUSDBG_CB((const char*)"***** bus_callback_rx_long_part - data available Callback = %03dB.\n", _pBus->get_rx_data_len());

	for(uint16_t i = 0; i < _pBus->get_rx_data_len(); i++){
		BUSDBG_CB((const char*)"%c,", _pBus->get_rx_data()[i]);
	}
	BUSDBG_CB((const char*)"%\n");

	// Smazu flag, tzn. data jsem si vyzvedl.
	_pBus->clear_rx_flag();*/
}

void Byzance::callback_overflow(uint8_t type){
	BUSDBG_CB((const char*)"***** bus_callback_overflow: type (%d) \n\r", type);
	switch (type) {
		case OVERFLOW_ERR_PLUS_LVL:
				BUSDBG_CB((const char*)"OVERFLOW_ERR_PLUS_LVL\n");
				break;
		case OVERFLOW_ERR_MSG_LVL:
				BUSDBG_CB((const char*)"OVERFLOW_ERR_MSG_LVL\n");
				break;
		default:
			break;
	}
}



void Byzance::callback_tx_failed(uint8_t type, message_struct * msg){
	BUSDBG_CB((const char*)"***** bus_callback_tx_failed: type (%d) \n\r", type);

	if(msg == NULL){
		BUSDBG_CB((const char*)"Nesahat na msg, je NULL.\n");
	}else{
		BUSDBG_CB((const char*)"topic.name=%s\n", msg->topic.c_str());
	}

	switch (type) {
		case TX_ERR_MSG_NOT_SAVED:
			BUSDBG_CB((const char*)"TX_ERR_MSG_NOT_SAVED\n");
			break;
		case TX_ERR_MSG_UNKNOWN_ITF:
				BUSDBG_CB((const char*)"TX_ERR_MSG_UNKNOWN_ITF\n");
				break;
		case TX_ERR_MSG_INVALID:
				BUSDBG_CB((const char*)"TX_ERR_MSG_INVALID\n");
				break;
		case TX_ERR_MSG_NOT_ENUMERATED:
				BUSDBG_CB((const char*)"TX_ERR_MSG_NOT_ENUMERATED\n");
				break;
		case TX_ERR_MSG_DEV_NOT_IN_LIST:
				BUSDBG_CB((const char*)"TX_ERR_MSG_DEV_NOT_IN_LIST\n");
				break;
		case TX_ERR_BASE_LVL:
				BUSDBG_CB((const char*)"TX_ERR_BASE_LVL\n");
				break;
		default:
			break;
	}
}



void Byzance::callback_connection_change(int16_t short_id){
	BUSDBG_CB((const char*)"***** callback_connection_change: Short ID = 0x%04X\n", short_id);
	ByzanceCore::_led_sys_speed = 1;	// Enumerace probehla, device ma nove Short ID.
}

void Byzance::callback_binary_transfered(void){
	BUSDBG_CB((const char*)"***** callback_binary_transfered\nDevice restart...\n\n");
	int32_t tmp = 1;

	// Zapisu flag pro update fw pro bootlader
	_int_mem->write_data(INTPART_CONFIG, INTMEM_OFFSET_NEW_FIRMWARE_SIZE, &tmp, INTMEM_SIZEOF_NEW_FIRMWARE_SIZE);

	for(uint8_t i = 0; i < 8; i++){
		ledRed.write(1); Thread::wait(20);
		ledRed.write(0); Thread::wait(100);
	}
	NVIC_SystemReset();
}

#endif







