#if defined(TARGET_BYZANCE_WRLSKITG2) ||  defined(TARGET_BYZANCE_BUSKITG2)

#include "ByzanceCore.h"
#include "Byzance_DEVICEG2.h"
#include "ByzanceDebug.h"
#include "ByzanceMacros.h"

#include "support_functions.h"

#include "ProtocolDefinitions.h"
#include "ProtocolBus.h"

/*
 * CALLBACK FUNCTIONS
 */
#include "DeviceG2Commands.h"
#include "DeviceG2Settings.h"
#include "DeviceG2Info.h"

#include "MqttBuffer.h"

/*
 * TODO: tyhle externy jsou prasečina
 * počítá se totiž s tím, že je má uživatel automaticky inicializované
 * což vůbec nemusí mít...
 */
extern DigitalOut		ledRed;
extern DigitalOut		ledGreen;
extern DigitalOut		ledSys;

#define ENABLE_LED_SYS1	1

PwmOut		*Byzance::_ledSys;
uint8_t		Byzance::_sysLedSpeed = 5;
char		*Byzance::_fullID;

Sender		*Byzance::_sender;
IntMem		*Byzance::_int_mem;

Thread		*Byzance::_thread_byzance;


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
	Byzance::_ledSys = new PwmOut(LED_SYS);
	Byzance::_sysLedSpeed = 5;

	/*
	 * FULL ID
	 */
	static char full_id[32];
	get_full_id(full_id);
	Byzance::_fullID = full_id;
	ByzanceLogger::info("DEVICE 24B FULL ID\t= %s\n", Byzance::_fullID);


	/*
	 * Init interni flash pameti
	 */
	Byzance::_int_mem->init();

	Byzance::_thread_byzance = new Thread(osPriorityNormal, 1024);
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
	Byzance::_sender = new Sender(NULL);
	_sender->attach_int_mem(_int_mem);

	_sender->attach_byzance_callback_rx_finished(callback_rx_finished);
	_sender->attach_byzance_callback_tx_finished(callback_tx_finished);
	_sender->attach_byzance_callback_tx_long_data(callback_rx_long_data);
	_sender->attach_byzance_callback_tx_long_part(callback_rx_long_part);
	_sender->attach_byzance_callback_overflow(callback_overflow);
	_sender->attach_byzance_callback_tx_failed(callback_tx_failed);

	_sender->attach_sender_callback_connection_change(&Byzance::callback_connection_change);
	_sender->attach_sender_callback_binary_transfered(&Byzance::callback_binary_transfered);

	_sender->init();

	return BYZANCE_OK;

}

Byzance_Err_TypeDef Byzance::disconnect(){

	return BYZANCE_OK;
}

void Byzance::thread_byzance() {
	static uint32_t			buffer_filled;
	static message_struct	msg;
	static uint8_t			cntr;

	Byzance::_ledSys->period(0.005f);

	// ledka bliká pomalu
	Byzance::_sysLedSpeed = 5;

	char rc = 0;

	while(true) {
		// device je pripojeny
		if(_sender->is_connected()){

			// ledka bliká rychle
			//Byzance::_sysLedSpeed = 1;


			// TODO Martin: komentar niz asi moc nesedi


			/*
			 * Tady asi běží dotazování Viktorového protokolu, jestli má něco k odeslání do Brokeru
			 *
			 * pokud je třeba něco z device (protokolu) poslat přes yodu do brokeru, zavolá se funkce
			 * ByzanceClient::send_device_message(msg);
			 *
			 * prefix yoda_xxx/device_out/ se ByzanceClient připojí sám
			 */



			// TODO Martin:
			// Odesilani z Device do Yody (co mi sem vlozis, to protokol prenese do yody, pak to jde z yody do homera)
			/*if(worker_chce_neco_poslat == true){
				sender->send_msg(&msg);
			}
*/



		// device neni pripojeny
		} else {
			// ledka bliká pomalu
		//	Byzance::_sysLedSpeed = 5;
		}

		// vynda se zprava z Viktoroveho protokolu
		// posle se workeru
		// worker uz odpovi uvnitr

		// Postupne vyndavani dat prenesenych protokolem z Yody do Device.
		// Muze se stat, ze nevyctu vsechny msg (MQTT_BUFFER_OK) najednou, ptz buffer bude busy. Pak to vyctu v dalsim behu.
		cntr = 0;
		do{
			if(_sender->recieved_buffer()->size(&buffer_filled) == MQTT_BUFFER_OK){
				// Vyndam zpravu a predam ji.
				if(buffer_filled != 0){
					BUSDBG_CB("[thread_byzance] pick_up_message #%d, send worker //TODO martin\n", cntr);
					_sender->recieved_buffer()->pick_up_message(&msg);

					// TODO Martin preda msg workerovi a zpracuje si to
				}
			}
			cntr++;
		}while((buffer_filled != 0) && (cntr < MQTT_BUFFER_CAPACITY));




		/*
		 * SYSTEM LED
		 */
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

void Byzance::callback_overflow(bool low_lvl){
	BUSDBG_CB((const char*)"***** bus_callback_overflow - %s\n\r", low_lvl ? "low_lvl" : "mqtt_buffer");
}


void Byzance::callback_tx_failed(void){
	BUSDBG_CB((const char*)"***** bus_callback_tx_failed\n");
}



void Byzance::callback_connection_change(int16_t short_id){
	BUSDBG_CB((const char*)"***** callback_connection_change: Short ID = 0x%04X\n", short_id);
	Byzance::_sysLedSpeed = 1;	// Enumerace probehla, device ma nove Short ID.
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







