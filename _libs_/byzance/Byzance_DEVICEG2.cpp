#if defined(TARGET_BYZANCE_WRLSKITG2) ||  defined(TARGET_BYZANCE_BUSKITG2)

#include "Byzance_DEVICEG2.h"


char				*ByzanceCore::_fullID;

Sender				*ByzanceCore::_sender;
IntMem				*Byzance::_intmem;

Thread				*Byzance::_thread_byzance;
ByzanceWorker		*worker;

Watchdog			*Byzance::_wd;
ByzanceSpi			*Byzance::_spi;

Callback<void(bool)> 	Byzance::_connection_change_callback;

bool				Byzance::_bin_transfered;		// Flag pro zpracovani nove prenesene binarky.
uint8_t 			Byzance::_bin_type;				// Typ prenesene binarky.
uint32_t 			Byzance::_bin_size;				// Velikost prenesene binarkjy ([Byte]).


void Byzance::init() {
	/*
	 * Console
	 */
#if defined(TARGET_BYZANCE_BUSKITG2)
	BYZANCE_DEVICE_INFO("BUSKITG2 Byzance init.\n");
#elif defined(TARGET_BYZANCE_WRLSKITG2)
	BYZANCE_DEVICE_INFO("WRLSKITG2 Byzance init.\n");
#endif


	// Nastavim a spustim watchdog
	Byzance::_wd = new Watchdog();
	Byzance::_wd->configure(10.0);

	LedModule::init();
	LedModule::set(LED_ID_SYS, LED_CODE_DISCONNECTED);

	Byzance::_bin_transfered = false;
	Byzance::_bin_type = 0;
	Byzance::_bin_size = 0;


	/*
	 * FULL ID
	 */
	static char full_id[32];
	get_full_id(full_id);
	ByzanceCore::_fullID = full_id;
	ByzanceLogger::info("DEVICE 12B FULL ID\t= %s\n", ByzanceCore::_fullID);

#if defined(TARGET_BYZANCE_WRLSKITG2)
	Byzance::_spi = new ByzanceSpi(PB_15, PB_14, PB_13);// Init spolecneho SPI.
#else
	Byzance::_spi = NULL;
#endif

	/*
	 * Init interni flash pameti
	 */
	Byzance::_intmem->init();


	/*
	 * Init workeru
	 */
	worker = ByzanceWorker::init(Byzance::_intmem, ByzanceCore::_sender);
}



/*
 * TODO: přidat dokumentaci :)
 */
Byzance_Err_TypeDef Byzance::connect() {
#if defined(TARGET_BYZANCE_BUSKITG2)
	BYZANCE_DEVICE_DEBUG("BUSKITG2 connect start.\n");
#elif defined(TARGET_BYZANCE_WRLSKITG2)
	BYZANCE_DEVICE_DEBUG("WRLSKITG2 connect start.\n");
#endif


	// INIT KOMUNIKACNIHO PROTOKOLU
	ByzanceCore::_sender = new Sender(NULL, Byzance::_spi);
	ByzanceCore::_sender->attach_int_mem(Byzance::_intmem);

	ByzanceCore::_sender->attach_byzance_callback_rx_finished(_callback_rx_finished);
	ByzanceCore::_sender->attach_byzance_callback_tx_finished(_callback_tx_finished);
	ByzanceCore::_sender->attach_byzance_callback_overflow(_callback_overflow);
	ByzanceCore::_sender->attach_byzance_callback_tx_failed(_callback_tx_failed);

	ByzanceCore::_sender->attach_byzance_callback_connected(_callback_connection_change);
	ByzanceCore::_sender->attach_byzance_callback_binary_transfered(_callback_binary_transfered);
    ByzanceCore::_sender->attach_watchdog(_wd);

	ByzanceCore::_sender->init();


	// INIT BYZANCE THREADU (Byzance thread pristupuje k objektum Senderu, Sender musi vzkniknout drive)
	Byzance::_thread_byzance = new Thread(osPriorityNormal, 2200);
	Byzance::_thread_byzance->start(&Byzance::_thread_byzance_function);

	return BYZANCE_OK;
}


Byzance_Err_TypeDef Byzance::disconnect(){
	return BYZANCE_OK;
}

void Byzance::_thread_byzance_function() {
	static uint32_t			buffer_filled;
	static message_struct	msg;
	static uint8_t			cntr;


	while(true) {
		// Zarizeni odpojeno.
		if(ByzanceCore::_sender->get_state() == DEV_STATE_UNKNOWN){
			LedModule::set(LED_ID_SYS, LED_CODE_DISCONNECTED);
		// Yoda umyslne odmitl toto zarizeni enumerovat.
		}else if(ByzanceCore::_sender->get_state() == DEV_STATE_DISCONNECTED){
			LedModule::set(LED_ID_SYS, LED_CODE_ENUMERATION_DISABLED);
		// Enumerace normalne probehla.
		}else if(ByzanceCore::_sender->get_state() == DEV_STATE_LOST){
			LedModule::set(LED_ID_SYS, LED_CODE_CONNECTION_LOST);
		}else{
			LedModule::set(LED_ID_SYS, LED_CODE_CONNECTED);

			// Vynda se zprava z Viktoroveho protokolu, posle se workeru a on uz odpovi uvnitr
			// Postupne vyndavani dat prenesenych protokolem z Yody do Device.
			// Muze se stat, ze nevyctu vsechny msg (MQTT_BUFFER_OK) najednou, ptz buffer bude busy. Pak to vyctu v dalsim behu.
			cntr = 0;
			do{
				buffer_filled = 0;
				//if(ByzanceCore::_sender->recieved_buffer()->size(&buffer_filled) == MQTT_BUFFER_OK){
				if(ByzanceCore::_sender->get_received_message_buffer_size(&buffer_filled) == MQTT_BUFFER_OK){

					// Vyndam zpravu a predam ji.
					if(buffer_filled != 0){
						BYZANCE_DEVICE_DEBUG("[thread_byzance] buffer_filled =%d\n", buffer_filled);
						BYZANCE_DEVICE_DEBUG("[thread_byzance] pick_up_message #%d, send to worker\n", cntr);
						//ByzanceCore::_sender->recieved_buffer()->pick_up_message(&msg);
						ByzanceCore::_sender->get_received_message_pick_up(&msg);

						BYZANCE_DEVICE_DEBUG("[thread_byzance] %s\n", msg.topic.c_str());
						worker->process(&msg);
					}
				}else{
					BYZANCE_DEVICE_ERROR("SELAHALO vyndavani z bufferu\n");
				}
				cntr++;
			}while((buffer_filled != 0) && (cntr < MQTT_BUFFER_CAPACITY));
		}


		// Zkontroluju, jestli nemam zareagovat na prenesenou binarku.
		if(Byzance::_bin_transfered == true){
			BYZANCE_DEVICE_DEBUG("[thread_byzance] Byzance::_bin_transfered == true\n");
			Byzance::_process_update(_bin_type); 			// Zavolam obsluhu zpracovani binarky.
			Byzance::_bin_transfered = false;				// Binarka zpracovano.
		}

		Byzance::_wd->service();	// Feed the dog.
		LedModule::run();			// Obsluha LED modulu.
		Thread::wait(10);			// Volba ovlivni rychlost LedModulu.
	}

}

/*
void Byzance::print_stack(void){
	BYZANCE_DEVICE_INFO("********************************************\n");
	BYZANCE_DEVICE_INFO("thread BYZANCE\n");
	BYZANCE_DEVICE_INFO("stack size = %d\n", Byzance::_thread_byzance->stack_size());
	BYZANCE_DEVICE_INFO("free stack = %d\n", Byzance::_thread_byzance->free_stack());
	BYZANCE_DEVICE_INFO("used stack = %d\n", Byzance::_thread_byzance->used_stack());
	BYZANCE_DEVICE_INFO("max stack = %d\n", Byzance::_thread_byzance->max_stack());
	BYZANCE_DEVICE_INFO("********************************************\n");
}
*/

void Byzance::_callback_rx_finished(const message_struct * msg){
	BYZANCE_DEVICE_DEBUG((const char*)"[BYZ] Callback: Rx MSG finished: %s.\n", msg->topic.c_str());
}

void Byzance::_callback_tx_finished(const message_struct * msg){
	BYZANCE_DEVICE_DEBUG((const char*)"[BYZ] Callback: Tx MSG finished: %s.\n", msg->topic.c_str());
}

void Byzance::_callback_overflow(uint8_t type){
	BYZANCE_DEVICE_ERROR((const char*)"[BYZ] Callback: overflow: type %d.\n", type);
	while(true){
		switch (type) {
			case OVERFLOW_ERR_PLUS_LVL:
				BYZANCE_DEVICE_ERROR((const char*)"OVERFLOW_ERR_PLUS_LVL\n");
				break;
			case OVERFLOW_ERR_MSG_LVL:
				BYZANCE_DEVICE_ERROR((const char*)"OVERFLOW_ERR_MSG_LVL\n");
				break;
			default:
				break;
		}
		Thread:: wait(200);
	}
}



void Byzance::_callback_tx_failed(uint8_t type, message_struct * msg){
	BYZANCE_DEVICE_ERROR((const char*)"[BYZ] Callback: Tx failed: type %d.\n", type);

	if(msg == NULL){
		BYZANCE_DEVICE_DEBUG((const char*)"Nesahat na msg, je NULL.\n");
	}else{
		BYZANCE_DEVICE_DEBUG((const char*)"topic.name=%s\n", msg->topic.c_str());
	}

	switch (type) {
		case TX_ERR_MSG_NOT_SAVED:
			BYZANCE_DEVICE_ERROR((const char*)"TX_ERR_MSG_NOT_SAVED\n");
			break;
		case TX_ERR_MSG_UNKNOWN_ITF:
			BYZANCE_DEVICE_ERROR((const char*)"TX_ERR_MSG_UNKNOWN_ITF\n");
			break;
		case TX_ERR_MSG_INVALID:
			BYZANCE_DEVICE_ERROR((const char*)"TX_ERR_MSG_INVALID\n");
			break;
		case TX_ERR_MSG_NOT_ENUMERATED:
			BYZANCE_DEVICE_ERROR((const char*)"TX_ERR_MSG_NOT_ENUMERATED\n");
			break;
		case TX_ERR_MSG_DEV_NOT_IN_LIST:
			BYZANCE_DEVICE_ERROR((const char*)"TX_ERR_MSG_DEV_NOT_IN_LIST\n");
			break;
		case TX_ERR_BASE_LVL:
			BYZANCE_DEVICE_ERROR((const char*)"TX_ERR_BASE_LVL\n");
			break;
		default:
			break;
	}
}

void Byzance::_callback_connection_change(int16_t short_id){
	BYZANCE_DEVICE_DEBUG((const char*)"[BYZ] Callback: Connection change: short_id=0x%03X.\n", short_id);
}

/*
 * callback se zavolá po transferu binárky
 * zapne se pouze globánlní flag
 * samotný update bootloaderu se provede v main vláknu, popř. se zapne flashflag pro update binárky
 */
void Byzance::_callback_binary_transfered(uint8_t bin_type){
	BYZANCE_DEVICE_DEBUG((const char*)"[BYZ] Callback: Bin transfered: bin_type=%s (%d), bin_size=%d\n", bin_type == BIN_TYPE_BOOT ? "BIN_TYPE_BOOT" : (bin_type == BIN_TYPE_FW ? "BIN_TYPE_FW" : "ERROR"), bin_type, bin_size);
	Byzance::_bin_type = bin_type;		// Poznamenam si typo binarky.

	Byzance::_bin_transfered = true;	// Nastavim flag, ze mam binarku pripravenou ke zpracovani.
	return;
}

uint32_t Byzance::get_stack_size(void) {
	return _thread_byzance->stack_size();
}

uint32_t Byzance::get_free_stack(void) {
	return _thread_byzance->free_stack();
}

uint32_t Byzance::get_used_stack(void) {
	return _thread_byzance->used_stack();
}

uint32_t Byzance::get_max_stack(void) {
	return _thread_byzance->max_stack();
}

void Byzance::attach_connection_change(void (*function)(bool)) {
	Byzance::_connection_change_callback.attach(function);
}



void Byzance::_process_update(uint8_t binary_type){
	BYZANCE_DEVICE_TRACE("[BYZ] _process_update entered.\n");
	uint32_t tmp, pom;

	// Zkontroluju, jestli je volan callback s validnim parametrem
	if(!((binary_type == (uint8_t)BIN_TYPE_BOOT) || (binary_type == (uint8_t) BIN_TYPE_FW))){
		BYZANCE_DEVICE_ERROR("[BYZ] Neplatny typ binarky (%d), return.\n", binary_type);
		return;
	}

	/*// fixme dat pryc:
	// fixme dat pryc:
	// fixme dat pryc:
	// fixme dat pryc:
	// fixme dat pryc:
	// fixme dat pryc:
	// fixme dat pryc:

	BYZANCE_DEVICE_DEBUG("ZAPISU: INTMEM_OFFSET_ACTUAL_FIRMWARE_SIZE\n", pom);
	tmp = 100000;
	pom = Byzance::_intmem->write_data(INTPART_CONFIG, INTMEM_OFFSET_ACTUAL_FIRMWARE_SIZE, &tmp, INTMEM_SIZEOF_ACTUAL_FIRMWARE_SIZE);
	if(pom != HAL_OK){
		BYZANCE_DEVICE_DEBUG("write_data B error = %d)\n", pom);
		BYZANCE_DEVICE_DEBUG("ZAPISU: INTMEM_OFFSET_ACTUAL_FIRMWARE_SIZE - chyba\n\n\n");
		return;
	}

	BYZANCE_DEVICE_DEBUG("ZAPISU: INTMEM_OFFSET_ACTUAL_FIRMWARE_SIZE - bylo to ok\n\n\n");
	// fixme dat pryc: - konec
	// fixme dat pryc: - konec
	// fixme dat pryc: - konec
	// fixme dat pryc: - konec
	Thread::yield();*/

	// Pokud je to bootloader, pak ho tady hned flashnu.
	switch(binary_type){
		case BIN_TYPE_FW:
			BYZANCE_DEVICE_DEBUG("[BYZ] Bezny FW, zapisu jen flag.\n");

			// zapise se flash_flag, ze ma bootloader prohodit binarky
			tmp = 1;
			pom = Byzance::_intmem->write_data(INTPART_CONFIG, INTMEM_OFFSET_FLASHFLAG, &tmp, INTMEM_SIZEOF_FLASHFLAG);
			if(pom != HAL_OK){
				BYZANCE_DEVICE_ERROR("[BYZ] write_data C error = %d)\n", pom);
				return;
			}
			break;


		case BIN_TYPE_BOOT:
			BYZANCE_DEVICE_DEBUG("[BYZ] Bootloader flashnu hned\n");

			// nacte si binarku z extmem
			struct_binary bin_backup;
			defaults_struct_bin(&bin_backup);
			pom = Byzance::_intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP, &bin_backup, sizeof(struct_binary));
			if(pom){
				BYZANCE_DEVICE_ERROR("[BYZ] binary read unsucessful (error=%d).", pom);
				return;
			}

			// Bootloader vetsi nez je jeho vyhrazeny prostor zahodim.
			if(bin_backup.size > INTMEM_SIZEOF_BOOTLOADER){
				BYZANCE_DEVICE_ERROR("[BYZ] Binarka bootloaderu je prilis velka, nezapisu ji do FLASH (%d > %d).", bin_backup.size, INTMEM_SIZEOF_BOOTLOADER);
				return;
			}

			char * ext_memory_buffer;
			ext_memory_buffer = (char *) malloc(ADDR_FLASH_DEVICE_PAGE_SIZE*sizeof(char));
			if(ext_memory_buffer == NULL){
				BYZANCE_DEVICE_ERROR("Malloc failed\n");

				BYZANCE_DEVICE_ERROR("********************************************\n");
				BYZANCE_DEVICE_ERROR("thread BYZANCE\n");
				BYZANCE_DEVICE_ERROR("stack size = %d\n", Byzance::_thread_byzance->stack_size());
				BYZANCE_DEVICE_ERROR("free stack = %d\n", Byzance::_thread_byzance->free_stack());
				BYZANCE_DEVICE_ERROR("used stack = %d\n", Byzance::_thread_byzance->used_stack());
				BYZANCE_DEVICE_ERROR("max stack = %d\n", Byzance::_thread_byzance->max_stack());
				BYZANCE_DEVICE_ERROR("********************************************\n");
				return;
			}

			// Spocitam si, kolik sektoru prepisu.
			tmp = bin_backup.size/ADDR_FLASH_DEVICE_PAGE_SIZE;
			if(bin_backup.size % ADDR_FLASH_DEVICE_PAGE_SIZE) tmp++;

			for(uint32_t i = 0; i < tmp; i++){
				_intmem->read_data(INTPART_BACKUP	, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE);
				_intmem->write_data(INTPART_FIRMWARE, i * ADDR_FLASH_DEVICE_PAGE_SIZE, (uint8_t*) ext_memory_buffer, ADDR_FLASH_DEVICE_PAGE_SIZE, true);
				Thread::yield();
				BYZANCE_DEVICE_DEBUG("[BYZ] Copied %8d KiB\n", (i + 1) * ADDR_FLASH_DEVICE_PAGE_SIZE);
			}

			// aktualizuje informace o firmware
			pom = Byzance::_intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_FIRMWARE, &bin_backup, sizeof(struct_binary));
			if(pom){
				BYZANCE_DEVICE_ERROR("[BYZ] binary update unsucessful (error=%d).", pom);
				return;
			}

			BYZANCE_DEVICE_DEBUG("[BYZ] Bootloader write finished.\n");
			break;

		default:
			BYZANCE_DEVICE_ERROR((const char*)"[BYZ] Unsupported binary type.\n");
			return;
	}
	BYZANCE_DEVICE_TRACE((const char*)"[BYZ] Uplne hotovo\n\n");
}

#endif


