#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "ByzanceLogger.h"
#include "ByzanceCore.h"
#include "YODA_general.h"
#include "macros_byzance.h"

#include "extmem_config.h"
#include "intmem_config.h"
#include "ByzanceSpi.h"

#include "ProtocolDefinitions.h"

/*
 * MQTT callback functions
 */
#include "YODA_Commands.h"
#include "YODA_Settings.h"
#include "YODA_Info.h"
#include "HttpServer.h"
#include "MqttBuffer.h"
#include "ByzanceClient.h"
#include "ByzanceWorker.h"

#include "error_codes.h"

#include "ESP8266.h"

#include "enum_trusted.h"

#include "byzance_extern_declaration.h"

#include "Flash.h"
#include "ByzanceReporter.h"

#if BYZANCE_SUPPORTS_6LOWPAN
#include "LowpanBR.h"
#include "NanostackRfPhyAtmel.h"
#include "NanostackInterface.h"
#include "rf_wrapper.h"
#endif

Thread*					Byzance::_thread_byzance;

char*					Byzance::_macaddr;
ExtMem*					Byzance::_extmem;
IntMem*					Byzance::_intmem;
NetworkInterface*		Byzance::_itf;

char*					ByzanceCore::_fullID;
//fixme dodelat zase navazani protokolu na dalsi veci
Sender*					ByzanceCore::_sender;
ByzanceWorker*			worker;

Watchdog*				Byzance::_wd;
ByzanceSpi*				Byzance::_spi;

// pokud zapnu link connection, tak se automaticky bude linková a clientová vrstva pokouset pripojit k internetu
bool					Byzance::_link_connection_enabled;
bool					Byzance::_link_connected;
bool					Byzance::_client_connected;

// zmena stavu pripojeni linkove vrstvy (ETH/WIFI)
Callback<void(bool)> 	Byzance::_link_connection_changed_callback;

// zmena stavu pripojeni MQTT vrstvy
Callback<void(bool)> 	Byzance::_client_connection_changed_callback;

// zmena stavu byzance knihovny
//Callback<void(state_new)> Byzance::_byzance_state_changed_callback;

Callback<void(void)>	Byzance::_restart_follows_callback;

#if BYZANCE_SUPPORTS_6LOWPAN
extern NanostackRfPhyAtmel rf_phy;
LoWPANNDInterface mesh;
static mem_stat_t heap_info;
#endif

#define THREAD_SIGNAL_NEW_MSG	0x01

/**********************************************
 **********************************************
 **********************************************
 ***
 ***      INIT AND DEINIT
 ***
 ***********************************************
 ***********************************************
 **********************************************/

Byzance_Err_TypeDef Byzance::init(){

	uint32_t tmp32 = 0;

	int rc = 0;

	_link_connection_enabled	= false;
	_link_connected				= false;
	_client_connected			= false;

	ByzanceCore::hook_attach();
	ByzanceCore::ticker_init();

	ByzanceCore::attach_restart_follows(&_restart_follows);

// returned back to master
#if defined(TARGET_BYZANCE_YODAG2)
    HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);
#endif

	/*
 	 * INPUTS REGISTRATION
 	 */
	if (ByzanceCore::_analogInputs == NULL) {
		ByzanceCore::_analogInputs = new vector<ByzanceAnalogInputRegistration>;
	}
	if (ByzanceCore::_digitalInputs == NULL) {
		ByzanceCore::_digitalInputs = new vector<ByzanceDigitalInputRegistration>;
	}
	if (ByzanceCore::_messageInputs == NULL) {
		ByzanceCore::_messageInputs = new vector<ByzanceMessageInputRegistration>;
	}

	// if module is inited for the fist time, return true
	// in that case start it and set some colour
	// in some special cases it could be inited from pre_init -> do nothing
    if(LedModule::start(50)){
    	LedModule::set(LED_ID_SYS, LED_CODE_DISCONNECTED);
    	BYZANCE_WARNING("byzance: led inited for the first time in Byzance class\n");
    } else {
    	LedModule::stop();
    	BYZANCE_WARNING("byzance: led inited earlier, not controlled by Byzance\n");
    }

	// New watchdog instance
	Byzance::_wd = new Watchdog();

	// Init spolecneho SPI.
	Byzance::_spi = new ByzanceSpi(MEM_MOSI, MEM_MISO, MEM_CLK);


	/*
	 * EXTMEM INIT
	 */
	external_spiflash spi_settings;

	#if defined(TARGET_BYZANCE_YODAG2)
		spi_settings.speed	 		= 5250000;
		spi_settings.manID	 		= 0x20;
		spi_settings.memType		= 0xBA;
	#elif defined(TARGET_BYZANCE_YODAG3E)
		spi_settings.speed	 		= 42000000;
		spi_settings.manID	 		= 0x01;
		spi_settings.memType		= 0x40;
	#else
		#error "Unknown target"
	#endif
	spi_settings.memCap 		= 0x17;
	spi_settings.size 			= SPIFLASH_SIZE;
	spi_settings.sectors 		= SPIFLASH_SECTORS;
	spi_settings.sector_size 	= SPIFLASH_SECTOR_SIZE;
	spi_settings.subsectors 	= SPIFLASH_SUBSECTORS;
	spi_settings.subsector_size = SPIFLASH_SUBSECTOR_SIZE;
	spi_settings.pages 			= SPIFLASH_PAGES;
	spi_settings.page_size 		= SPIFLASH_PAGE_SIZE;
	spi_settings.otp_bytes 		= SPIFLASH_OTP_BYTES;
	spi_settings.spi_csn		= MEM_CS;

	rc = Byzance::_extmem->init(&spi_settings, Byzance::_spi);
	if(rc==0){
		BYZANCE_TRACE("byzance: init: extmem init OK\n");
	} else {
		BYZANCE_ERROR("byzance: init: extmem init ERROR\n");
		ByzanceCore::catastropic_failure();
	}

	if(Byzance::_extmem==NULL){
		BYZANCE_TRACE("byzance: init: JE TO NULL\n");
	}

	/*
	 * extmem class for user
	 */
	Flash::init(_extmem);

	/*
	 * Init interni flash pameti
	 */
	Byzance::_intmem->init();

	/*
	 * Init configurator
	 */
	rc = Configurator::init(_extmem);
	if(rc){
		BYZANCE_ERROR("byzance: init: configurator init failed (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	/*
	 * Init mqtt manager
	 */
	rc = MqttManager::init(_extmem);
	if(rc){
		BYZANCE_ERROR("byzance: init: mqtt manager init failed (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	/*
	 * Init binary manager
	 */
	rc = BinManager::init(_extmem, _intmem);
	if(rc){
		BYZANCE_ERROR("byzance: init: binary manager init failed (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	BinManager::attach_state_changed(&_callback_binmgr_state_changed);

	/*
	 * FIX BUILD ID
	 */
	rc = BinManager::fix_build_id(get_byzance_build_id());
	if(rc>0) {

		BYZANCE_WARNING("byzance: init: Firmware has changed (PROBABLY PROGRAMMED VIA ST-LINK)\n");

		// REMOVE 'TRUSTED' STATUS
		BYZANCE_DEBUG("byzance: removing 'trusted' status\n");
		rc = Configurator::set_trusted(TRUSTED_NONE);
		if(rc){
			BYZANCE_ERROR("byzance: init: extmem write error, catastrophic failure (code=%d)\n", rc);
			ByzanceCore::catastropic_failure();
		}

	} else if (rc==0) {
		BYZANCE_WARNING("byzance: init: build id check OK\n");
	} else {
		ByzanceCore::catastropic_failure();
	}

	/*
	 * Backup
	 */
	rc = BinManager::backup_start();
	if(rc == BINMGR_BACKUP_STARTED){

		BYZANCE_WARNING("byzance: backup started\n");


	} else if (rc == BINMGR_SKIPPED){

		BYZANCE_WARNING("byzance: no backup is needed\n");

	} else {

		BYZANCE_ERROR("byzance: backup error = %d\n", rc);

	}

	/*
	 * Device list
	 */
	if(DevList::lock(5000) == DEVLIST_OK){

		rc = DevList::init(Byzance::_extmem);

		if(rc == DEVLIST_OK){
			BYZANCE_TRACE("byzance: devlist init OK\n");
		} else {
			BYZANCE_ERROR("byzance: devlist init ERROR 0x%02X\n", rc);
		}

		DevList::unlock();

	} else {

		BYZANCE_ERROR("byzance: nepodarilo se locknout devlist kvuli inicializaci\n");
		return BYZANCE_GENERAL_ERROR;
	}

#if defined(TARGET_BYZANCE_YODAG3E)
	/*
	 * LowpanBR - only if netsource is not lopwan and lowpanbr flag is set
	 */
	Configurator::get_lowpanbr(&tmp32);
	if(tmp32){
		Configurator::get_netsource(&tmp32);
		if(tmp32 != NETSOURCE_6LOWPAN){
			LowpanBR::init(&_itf);
		} else {
			BYZANCE_ERROR("byzance: invalid configuration - netsource is lowpan while lowpanbr flag set\n");
		}
	}

#endif

	/*
	 * GET FULL ID
	 */
	static char full_id[32];
	get_fullid(full_id);
	ByzanceCore::_fullID = full_id;

	/*
	 * KOMUNIKCNI PROTOCOL
	 */
#ifdef BEZ_SENDERU
    ByzanceCore::_sender = new Sender(Byzance::_extmem, Byzance::_spi);
    // ByzanceCore::_sender->attach_dev_list(); 	// todo - viz hw251
    ByzanceCore::_sender->attach_byzance_callback_rx_finished(_callback_rx_finished);
    ByzanceCore::_sender->attach_byzance_callback_tx_finished(_callback_tx_finished);
    ByzanceCore::_sender->attach_byzance_callback_overflow(_callback_overflow);
    ByzanceCore::_sender->attach_byzance_callback_tx_failed(_callback_tx_failed);
    ByzanceCore::_sender->attach_byzance_callback_new_device_found(_callback_new_device_found);
    ByzanceCore::_sender->attach_watchdog(_wd);

    ByzanceCore::_sender->init();
#endif

	/*
	 * LAUNCH flag reset
	 */
    Configurator::get_launched(&tmp32);
	if(tmp32){
		Configurator::set_launched(0);
		BYZANCE_WARNING("byzance: launch flag reset\n");
	} else {
		BYZANCE_WARNING("byzance: launch flag missing\n");
	}


	// byzance thread se musi pustit az jsou vsechny operace s extmem dokoncene, neznamo proc
	BYZANCE_TRACE("byzance: pousti se thread_byzance\n");

	// thread zatím sežral maximálně 5440 bytu, 5.12.2016
	// todo: pořešit priority vláken
	Byzance::_thread_byzance = new Thread(osPriorityNormal, 8192);
	Byzance::_thread_byzance->start(&Byzance::_thread_byzance_function);

    return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::deinit(){

	// not implemented yet

	return BYZANCE_GENERAL_ERROR;
}

/**********************************************
 **********************************************
 **********************************************
 ***
 ***      CONFIGURATOR METHODS RELATED TO BOOTLOADER
 ***
 ***********************************************
 ***********************************************
 **********************************************/


Byzance_Err_TypeDef Byzance::get_flashflag(uint32_t *val){

	Configurator::get_flashflag(val);

	return BYZANCE_OK;

}

Byzance_Err_TypeDef Byzance::get_autobackup(uint32_t *val){

	Configurator::get_autobackup(val);

	return BYZANCE_OK;

}

Byzance_Err_TypeDef Byzance::get_blreport(uint32_t *val){

	Configurator::get_blreport(val);

	return BYZANCE_OK;

}

Byzance_Err_TypeDef Byzance::get_wdenable(uint32_t *val){

	Configurator::get_wdenable(val);

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_wdtime(uint32_t *val){

	Configurator::get_wdtime(val);

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_netsource(uint32_t *val){

	Configurator::get_netsource(val);

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_alias(char* val){

	Configurator::get_alias(val);

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_trusted(uint32_t* val){

	Configurator::get_trusted(val);

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_backuptime(uint32_t *val){

	Configurator::get_backuptime(val);

	return BYZANCE_OK;
}


Byzance_Err_TypeDef Byzance::get_webview(uint32_t *val){

	Configurator::get_webview(val);

	return BYZANCE_OK;
}


Byzance_Err_TypeDef Byzance::get_webport(uint32_t *val){

	Configurator::get_webport(val);

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_timeoffset(uint32_t* val){

	Configurator::get_timeoffset(val);

	return 	BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_timesync(uint32_t *val){

	Configurator::get_timesync(val);

	return 	BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_lowpanbr(uint32_t *val){

	Configurator::get_lowpanbr(val);

	return 	BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_restartbl(uint32_t *val){

	Configurator::get_restartbl(val);

	return 	BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::set_restartbl(uint32_t val){

	Configurator::set_restartbl(val);

	return 	BYZANCE_OK;
}

/**********************************************
 **********************************************
 **********************************************
 ***
 ***      MISCELLANIOUS METHODS
 ***
 ***********************************************
 ***********************************************
 **********************************************/

Byzance_Err_TypeDef Byzance::get_revision(uint32_t* val){

	//get_revision();
	// todo implement

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_uptime(uint32_t* val){

	//return ByzanceCore::uptime;

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_full_id(char* val){
	//return ByzanceCore::_fullID;

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_supply_voltage(float* val){

	/*

	#if defined(TARGET_BYZANCE_YODAG2)
		return 0;
	#elif defined(TARGET_BYZANCE_YODAG3E)
		// PWR_MEAS
		AnalogIn	ain(PF_4);
		return ain.read()*54.55;
	#endif

	*/
}

void Byzance::led_module(bool state){
	if(state){
		LedModule::start(50);
	} else {
		LedModule::stop();
	}
}

/**********************************************
 **********************************************
 **********************************************
 ***
 ***      BYZANCE IO METHODS
 ***
 ***********************************************
 ***********************************************
 **********************************************/

// implemented in core

/**********************************************
 **********************************************
 **********************************************
 ***
 ***      CONNECTION RELATED METHODS
 ***
 ***********************************************
 ***********************************************
 **********************************************/

/*
 * Byzance knihovna se připojí k Brokeru a pustí HTTP server
 */
Byzance_Err_TypeDef Byzance::connect() {

	uint32_t tmp32 = 0;

	Configurator::get_netsource(&tmp32);
	switch(tmp32){

		case NETSOURCE_DISABLED:
			BYZANCE_WARNING("byzance: network interface disabled\n");
			return BYZANCE_INVALID_INTERFACE;

#if BYZANCE_SUPPORTS_ETHERNET
		case NETSOURCE_ETHERNET:
			/*
			 * ETHERNET - CREATE INSTANCE
			 */
			if(_itf == NULL){
				_itf = new EthernetInterface();
				BYZANCE_DEBUG("byzance: ethernet interface created\n");
			} else {
				BYZANCE_DEBUG("byzance: ethernet interface already exists\n");
			}
			break;
#endif

#if BYZANCE_SUPPORTS_6LOWPAN
		case NETSOURCE_6LOWPAN:{
			ns_hal_init(NULL, 15920,  NULL,&heap_info);	//inicializace RAM
			int16_t rc = mesh.initialize(&rf_phy);			//inicializace mesh api
			if(rc < 0){
				switch(rc){
				case NSAPI_ERROR_DEVICE_ERROR:
					BYZANCE_ERROR("byzance: lowpan mesh api error - probably hardware problem (WEXP not connected)\n");
					break;
				default:
					BYZANCE_ERROR("byzance: lowpan mesh api error - other error %d\n",rc);
				}
			}
			/*
			 * 6LOWPAN - CREATE MESH INSTANCE
			 */
			if(_itf == NULL){
				_itf = (NetworkInterface*)&mesh;
				BYZANCE_DEBUG("byzance: mesh interface created\n");
			} else {
				BYZANCE_DEBUG("byzance: mesh interface already exists\n");
			}
		}
			break;
#endif

#if BYZANCE_SUPPORTS_WIFI
		case NETSOURCE_WIFI:
			BYZANCE_ERROR("byzance: wifi not supported yet\n");
#endif

		default:

			BYZANCE_ERROR("byzance: unknown connection interface = %d\n", tmp32);

			return BYZANCE_LINKED_DOWN;
	}

	if(tmp32){
		// inicilizace clienta
		ByzanceClient::init(Byzance::_extmem, ByzanceCore::_fullID);
		ByzanceClient::set_netsource((Netsource_t)tmp32);

		// pokud client zahodí nějakou zprávu, vyvolá se tento callback
		ByzanceClient::attach_msg_thrown(&_client_msg_thrown);
		// nova zprava v clientovi
		ByzanceClient::attach_msg_rcvd(&_client_msg_rcvd);
		// pokud se klient odpoji nebo pripoji, vyvola se tento callback
		ByzanceClient::attach_connection_change(&_client_connection_change);

		// zapne pripojovaci flag
		// samotne pripojeni probehne v Byzance threadu
		_link_connection_enabled = 1;
	}

	Configurator::get_webview(&tmp32);
	if(tmp32){
		BYZANCE_LOG("byzance: webview enabled, launching now\n");
		// inicializace HTTP serveru
		HttpServer::init(Byzance::_extmem);
	} else {
		BYZANCE_LOG("byzance: webview disabled\n");
	}

    return BYZANCE_OK;
}

/*
 * Byzance knihovna se odpojí od Brokeru a zastaví HTTP server
 */
Byzance_Err_TypeDef Byzance::disconnect() {
	ByzanceClient::disconnect();
	HttpServer::stop();
    return BYZANCE_OK;
}

const char* Byzance::get_ip_address(){
	if(_link_connected){
		return _itf->get_ip_address();
	}
	return "0.0.0.0";
}

const char* Byzance::get_mac_address(){
	if(_link_connected){
		return _itf->get_mac_address();
	}
	return "00:00:00:00:00:00";
}

void Byzance::attach_link_connection_changed(void (*function)(bool)) {
	Byzance::_link_connection_changed_callback = callback(function);
}

void Byzance::attach_client_connection_changed(void (*function)(bool)) {
	Byzance::_client_connection_changed_callback = callback(function);
}

/**********************************************
 **********************************************
 **********************************************
 ***
 ***      RESTART RELATED METHODS
 ***
 ***********************************************
 ***********************************************
 **********************************************/

void Byzance::restart(time_t sec){

}

void Byzance::restart_postpone(time_t sec) {
	BYZANCE_DEBUG("byzance: request to postpone restart for %d sec\n", sec);
	ByzanceCore::restart(sec);
}

time_t Byzance::restart_pending() {
	BYZANCE_DEBUG("byzance: restart_pending returns %d sec\n", ByzanceCore::restart_pending);
	return ByzanceCore::restart_pending;
}

void Byzance::attach_restart_follows(void (*function)(void)) {
	_restart_follows_callback = callback(function);
}

void Byzance::_thread_byzance_function() {

	static uint32_t			buffer_filled;
	static message_struct	msg;
	static uint8_t			cntr;
	int rc = 0;
	uint32_t tmp32 = 0;

	//state_new previous_state;
	//memcpy(&previous_state, &ByzanceCore::state, sizeof(state_new));

	BYZANCE_DEBUG("byzance: thread has been launched\n");

	while(true) {

		/*
		 * Handle some processes like
		 * - automatic backup create
		 */

		BinManager::yield();

		// when autobackup is disabled during backup process,
		// backup process is stopped

		Configurator::get_autobackup(&tmp32);
		if((!tmp32) && BinManager::is_busy(BIN_COMPONENT_BACKUP)){

			BinManager::backup_stop();
			BYZANCE_WARNING("processes: backup process has been stopped because autobackup has been disabled\n");
		}

		/*
		 * LED module
		 */
		if(BinManager::is_busy()){

			LedModule::set(LED_ID_SYS, LED_CODE_BUSY);

		} else {
			if(ByzanceClient::is_connected()){
#if defined(TARGET_BYZANCE_YODAG2)
				LedModule::set(LED_ID_SYS, LED_CODE_CONNECTED);
#elif defined(TARGET_BYZANCE_YODAG3E)
				LedModule::set(LED_ID_RGB, LED_COLOR_CONNECTED, LED_CODE_CONNECTED);
#endif
			} else {
#if defined(TARGET_BYZANCE_YODAG2)
				LedModule::set(LED_ID_SYS, LED_CODE_DISCONNECTED);
#elif defined(TARGET_BYZANCE_YODAG3E)
				LedModule::set(LED_ID_RGB, LED_COLOR_DISCONNECTED, LED_CODE_DISCONNECTED);
#endif
			}
		}

		/*
		 * Connect procedura
		 */
		if(_link_connection_enabled){
			if(!_link_connected){
				BYZANCE_WARNING("byzance: Yoda is disconnected. Connecting...\n");
				Byzance::_wd->service();		// Feed the dog.

				/**************************************
				 *
				 * CONNECT INTERFACE
				 *
				 **************************************/

				BYZANCE_INFO("byzance: using interface: ");

				Configurator::get_netsource(&tmp32);
				switch(tmp32){
				case NETSOURCE_ETHERNET:
					BYZANCE_INFO("ethernet\n");
					break;
				case NETSOURCE_WIFI:
					BYZANCE_INFO("wifi\n");
					break;
				case NETSOURCE_6LOWPAN:
					BYZANCE_INFO("6lowpan\n");
					break;
				}

				/*
				 * ETHERNET - CONNECT
				 */
				BYZANCE_DEBUG("byzance: interface connecting\n");
				rc = _itf->connect();
				BYZANCE_DEBUG("byzance: connect passed\n");
				//wait_ms(100);
				if(!rc){
					BYZANCE_WARNING("byzance: interface is connected\n");
					_link_connected = 1;
					BYZANCE_LOG("byzance: interface ip = %s\n", _itf->get_ip_address());
					BYZANCE_INFO("byzance: interface mac = %s\n", _itf->get_mac_address());
					//setting up dns client for lowpan
					if(tmp32 == NETSOURCE_6LOWPAN){
						//get ipv6 border router address
						char d[64];
						if(mesh.getRouterIpAddress(d,sizeof(d))){
							SocketAddress dns;
							dns.set_ip_address(d);
							_itf->add_dns_server(dns);	//add it as DNS server
						}
					}
					// pointery na ethernet se predaji poddruzenym sluzbam
					// sluzby se v dalsim kroku nastartuji
					ByzanceClient::init_itf(Byzance::_itf);
					HttpServer::init_itf(Byzance::_itf);

				} else {
					BYZANCE_WARNING("byzance: interface connect failed (err=%d)\n", rc);
				}

				/*
				 * pripojilo se to, inicializujeme zbytek
				 */
				if(_link_connected){
					worker = ByzanceWorker::init(_extmem, _intmem);
					ByzanceWorker::init_itf(_itf);

					//ByzanceWorker::attach_state_changed(&_callback_worker_state_changed);

					// TODO: asi úplně zbytečné
					wait_ms(100);

					Byzance::_wd->service();		// Feed the dog.

					BYZANCE_TRACE("byzance: loading mqtt connection informations\n");
					struct_mqtt connection;
					rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &connection, sizeof(struct_mqtt));
					if(rc){
						BYZANCE_ERROR("byzance: init: extmem read error, catastrophic failure (code=%d)\n", rc);
						ByzanceCore::catastropic_failure();
					}

					BYZANCE_TRACE("byzance: connecting to NORMAL mqtt broker\n");
					ByzanceClient::connect(&connection);

					HttpServer::run();

					Byzance::_wd->service();		// Feed the dog.

					/*
					 * CALLBACK FOR USER
					 */
					if(_link_connection_changed_callback){
						_link_connection_changed_callback.call(true);
					}

					// update binary trusted status

					Configurator::get_trusted(&tmp32);
					if(tmp32==TRUSTED_NONE){
						BYZANCE_ERROR("byzance: writing TRUSTED\n");
						Configurator::set_trusted(TRUSTED_CONNECTED);
						BYZANCE_WARNING("byzance: binary trusted status updated to 'CONNECTED'\n");
					}

				// link not connected
				} else {

				}
			}
		}


		// make binary verified and begin backup procedure if there is no backup

		Configurator::get_trusted(&tmp32);
		if(tmp32!=TRUSTED_VERIFIED){

			Configurator::get_backuptime(&tmp32);
			if(ByzanceCore::uptime>tmp32){

				/*
				 * update "verified" status
				 */
				Configurator::set_trusted(TRUSTED_VERIFIED);
				BYZANCE_WARNING("byzance: binary trusted status updated to 'VERIFIED'\n");

				/*
				 * run backup procedure
				 */

				Configurator::get_autobackup(&tmp32);
				if(tmp32){
					rc = BinManager::backup_start(true);
					if(rc == BINMGR_ERROR_BUSY){
						BYZANCE_WARNING("byzance: backup busy - probably running from init\n");
					} else if (rc == BINMGR_BACKUP_STARTED){
						BYZANCE_WARNING("byzance: backup has started\n");
						//ByzanceReporter::report(REPORT_EVENT_BACKUP_START);
					} else if (rc == BINMGR_SKIPPED){
						BYZANCE_WARNING("byzance: backup is valid\n");
					} else {
						BYZANCE_ERROR("byzance: backup error = %d\n", rc);
					}
				}

			}
		}

		Byzance::_wd->service();	// Feed the dog.

		/*******
		 *
		 *
		 *
		 * sem se program dostane pouze pokud je linková vrstva spojená
		 *
		 *
		 *
		 */
		if(!_link_connected){
			BYZANCE_TRACE("byzance: link is not connected yet\n");
			Thread::wait(100);
			continue;
		}

		/*
		 * Předávání zpráv mezi Senderem a Clientem
		 */

		if(ByzanceClient::is_connected()){

			/*
			0 -> wait for any signal
			1 -> wait 1ms
			*/
			osEvent evt = Thread::signal_wait(0, 1);
			if (evt.value.signals & THREAD_SIGNAL_NEW_MSG){

				BYZANCE_TRACE("byzance: -signal rcvd\n");

				rc = 0;

				do{
					rc = ByzanceClient::get_message(&msg);
					if(rc == 0){
						/*
						 * Tady se zpracovává zpráva určená Yodovi
						 * prefix topic yoda_XXX/ je useknuty
						 */

						// fixme bez wait + debug hlasky to chcipa pri prenosu binark z hpomera na yodu
						BYZANCE_TRACE("byzance: pred workerem\n");
						BYZANCE_TRACE("topic=%s\n", msg.topic.c_str());

						worker->process(&msg);
						BYZANCE_TRACE("byzance: po workeru\n");
					}
				} while(rc==0);

			}

#ifdef BEZ_SENDERU
			rc = ByzanceClient::get_message(DEVTYPE_DEVICE, &msg);
			if(rc == 0){
				BYZANCE_INFO("byzance: available message homer->device\n");
				// Tady se zpráva předá Viktorovému protokolu, prefix topic yoda_XXX/device_in/XXXX je useknuty
				if(ByzanceCore::_sender->send_msg(&msg) != MQTT_BUFFER_OK){
					BYZANCE_ERROR("byzance: Ztrata MQTT msg -> buffer preplneny.");
				} else {

				}
			}
#endif

			// long-term worker process
			//if((ByzanceCore::state.backup_busy)||(ByzanceCore::state.buffer_busy)){
				worker->yield();
			//}

		} else {
			// disconnected -> nothing to do
			Thread::wait(100);
		}

#ifdef BEZ_SENDERU
		/*
		 * Tady asi běží dotazování Viktorového protokolu, jestli má něco k odeslání do Brokeru
		 *
		 * pokud je třeba něco z device (protokolu) poslat přes yodu do brokeru, zavolá se funkce
		 * ByzanceClient::send_device_message(msg);
		 *
		 * prefix yoda_xxx/device_out/ se ByzanceClient připojí sám
		 */

		// Postupne odesilani dat z protokol bufferu, budu se pokouset jen nekolikrat.
		// Muze se stat, ze nevyctu vsechny MQTT_BUFFER_OK, ptz buffer bude busy. Pak to vyctu v dalsim behu.
		cntr = 0;
		do{
			// stare zamecky: if(ByzanceCore::_sender->recieved_buffer()->size(&buffer_filled) == MQTT_BUFFER_OK){
			if(ByzanceCore::_sender->get_received_message_buffer_size(&buffer_filled) == MQTT_BUFFER_OK){
				// Vyndam zpravu a predam ji.
				if(buffer_filled != 0){
					BYZANCE_INFO("byzance: available message device->homer\n", cntr);
					// stare zamecky: ByzanceCore::_sender->recieved_buffer()->pick_up_message(&msg);
					ByzanceCore::_sender->get_received_message_pick_up(&msg);
					ByzanceClient::send_message(DEVTYPE_DEVICE, &msg);
				}
			}

			cntr++;
		}while((buffer_filled != 0) && (cntr < MQTT_BUFFER_CAPACITY));
#endif

	}
}

#ifdef BEZ_SENDERU
void Byzance::_callback_rx_finished(const message_struct * msg){
	UNUSED(msg);
	BYZANCE_TRACE((const char*)"byzance: callback: Rx MSG finished success: %s.\n", msg->topic.c_str());
}

void Byzance::_callback_tx_finished(const message_struct * msg){
	UNUSED(msg);
	BYZANCE_TRACE((const char*)"byzance: callback: Tx MSG finished success: %s.\n", msg->topic.c_str());
}

void Byzance::_callback_overflow(uint8_t type){
	BYZANCE_ERROR((const char*)"byzance: callback: overflow: type %d.\n", type);
	switch (type) {
		case OVERFLOW_ERR_PLUS_LVL:
				BYZANCE_ERROR((const char*)"byzance: callback: OVERFLOW_ERR_PLUS_LVL\n");
				break;
		case OVERFLOW_ERR_MSG_LVL:
				BYZANCE_ERROR((const char*)"byzance: callback: OVERFLOW_ERR_MSG_LVL\n");
				break;
		default:
			break;
	}
}

void Byzance::_callback_tx_failed(uint8_t type, message_struct * msg){

	BYZANCE_ERROR((const char*)"byzance: callback: Tx MSG failed: type %d.\n", type);

	//FIXME co je to tady za zpracovani jsonu kdyz je to tx failed?

	// příchozí data jsou zatím neurčitého typu
	// proto zvaliduju, jestli je to JSON objekt
	picojson::value		json_data_incomming;

	// odchozí data budou typu JSON objekt
	picojson::object json_object_outcomming;

	string outcomming_topic_name;

	/*
	 * zvaliduje se příchozí JSON
	 * vloží se do něho mid, response
	 */
	if(msg!=NULL){
		char rc;

		// u tohoto callbacku jsou všechny zprávy typu odpověď a jsou to errory
		json_object_outcomming["status"] = picojson::value("error");

		rc = ByzanceJson::validate(msg, json_data_incomming);
		if(rc){
			BYZANCE_ERROR("byzance: json invalid (error=%d)\n", rc);
			json_object_outcomming["error"] = picojson::value("invalid json");
			json_object_outcomming["error_code"] = picojson::value((double)rc);
		} else {
			BYZANCE_TRACE("byzance: json ok\n");

			// vložím od ochozího jsonu stejný mid, jako je příchozí mid
			json_object_outcomming["mid"] = picojson::value(json_data_incomming.get("mid").get<string>().c_str());

			#if ENABLE_JSON_CONSOLE
			ByzanceJson::show(json_data_incomming);
			#endif

		}

		// do odchozího topicu se zkopíruje příchozí
		// *_in/* se nahradí za *_out/*

		outcomming_topic_name = msg->topic;

		std::size_t pos = outcomming_topic_name.find("_in/");
		if (pos != string::npos ) {
			outcomming_topic_name.replace(pos, 4, "_out/" );   // 4 = length("_in/)
		}

		BYZANCE_TRACE("byzance: outcomming topic = %s\n", outcomming_topic_name.c_str());
	}

	switch (type) {
		case TX_ERR_MSG_NOT_SAVED:
			BYZANCE_ERROR("byzance: device %s is not saved\n");
			if(msg!=NULL){
				json_object_outcomming["error"] = picojson::value("device is not saved");
				json_object_outcomming["error_code"] = picojson::value((double)ERROR_CODE_TX_MSG_NOT_SAVED);
			}
			break;
		case TX_ERR_MSG_UNKNOWN_ITF:
			BYZANCE_ERROR("byzance: device has unknown interface\n");
			if(msg!=NULL){
				json_object_outcomming["error"] = picojson::value("unknown interface");
				json_object_outcomming["error_code"] = picojson::value((double)ERROR_CODE_TX_MSG_UNKNOWN_ITF);
			}
			break;
		case TX_ERR_MSG_INVALID:
			BYZANCE_ERROR("byzance: message is invalid\n");
			if(msg!=NULL){
				json_object_outcomming["error"] = picojson::value("message is invalid");
				json_object_outcomming["error_code"] = picojson::value((double)ERROR_CODE_TX_MSG_INVALID);
			}
			break;
		case TX_ERR_MSG_NOT_ENUMERATED:
			BYZANCE_ERROR("byzance: device is not connected\n");
			if(msg!=NULL){
				json_object_outcomming["error"] = picojson::value("device is not connected");
				json_object_outcomming["error_code"] = picojson::value((double)ERROR_CODE_TX_MSG_NOT_ENUMERATED);
			}
			break;

		case TX_ERR_MSG_DEV_NOT_IN_LIST:
			BYZANCE_ERROR("byzance: device not in list\n");
			if(msg!=NULL){
				json_object_outcomming["error"] = picojson::value("device not in list");
				json_object_outcomming["error_code"] = picojson::value((double)ERROR_CODE_TX_MSG_DEV_NOT_IN_LIST);
			}
			break;

		case TX_ERR_BASE_LVL:
			BYZANCE_ERROR("byzance: error while sending\n");
			if(msg!=NULL){
				json_object_outcomming["error"] = picojson::value("error while sending");
				json_object_outcomming["error_code"] = picojson::value((double)ERROR_CODE_TX_BASE_LVL);
			}
			break;
		default:
			BYZANCE_ERROR("byzance: general error while sending\n");
			if(msg!=NULL){
				json_object_outcomming["error"] = picojson::value("general error while sending");
				json_object_outcomming["error_code"] = picojson::value((double)ERROR_CODE_GENERAL_ERROR);
			}
			break;
	}

	if(msg!=NULL){
		#if ENABLE_JSON_CONSOLE
		ByzanceJson::show(json_object_outcomming);
		#endif

		string response = picojson::value(json_object_outcomming).serialize();
		BYZANCE_DEBUG("byzance: response len = %d\n", response.length());

		if(!response.empty()){
			message_struct msg_out;
			msg_out.topic = outcomming_topic_name;
			msg_out.payload = response;

			ByzanceClient::send_message(DEVTYPE_DEVICE, &msg_out);
			BYZANCE_TRACE("byzance: response sent\n");

		} else {
			BYZANCE_ERROR("byzance: response serialize error\n");
		}
	}
}

void Byzance::_callback_new_device_found(char * pcFullID){
	int16_t short_id;
	StateEnum_TypeDef state;

	if(DevList::lock() == DEVLIST_OK){
		DevList::get_short_id(&short_id, pcFullID);
		DevList::get_state(&state, pcFullID);
		BYZANCE_INFO(">>>>>>>> New Device %s (0x%04X, state=%d)\n", pcFullID, short_id, state);

		// vyrobí JSON s povinnýma labelama
		picojson::object json_object_outcomming;
		json_object_outcomming["deviceId"] = picojson::value(pcFullID);
		json_object_outcomming["state"] = picojson::value("connected");

		// serializuje a odešle do brokeru
		string str = picojson::value(json_object_outcomming).serialize();

		message_struct 	msg;
		msg.topic += "device_out/";
		msg.topic += pcFullID;
		msg.topic += "/report_out/device";
		msg.payload = str;

		ByzanceClient::send_message(DEVTYPE_YODA, &msg);

		DevList::unlock();

	} else {
		BYZANCE_ERROR("byzance: nepodarilo se locknout devlist, neprobehl callback_new_device_found")
	}
}
#endif

/*
 * Klient z nějakého důvodu zahodil zprávu
 */
void Byzance::_client_msg_thrown(uint32_t code){
	BYZANCE_ERROR("byzance: client thrown away incomming message for some reason (code=%d)\n", code);
}

/*
 * Klient přijal novou zprávu
 */
void Byzance::_client_msg_rcvd(void){
	BYZANCE_TRACE("byzance: callback: client new msg\n");
	_thread_byzance->signal_set(THREAD_SIGNAL_NEW_MSG);
}

/*
 * Zmena pripojeni v MQTT clientu
 */
void Byzance::_client_connection_change(bool connected){

	if(connected){
		/*
		 * REPORT TO HOMER THAT CLIENT IS READY
		 */
		BYZANCE_WARNING("byzance: client connection change - NOW CONNECTED\n");

		ByzanceReporter::report(REPORT_EVENT_WELCOME);

	} else {
		BYZANCE_WARNING("byzance: client connection change - NOW DISCONNECTED\n");

		// no need to report disconnect event because there is no possibility to deliver it
	}

	/*
	 * CALLBACK FOR USER
	 */
	if(_client_connection_changed_callback){
		_client_connection_changed_callback.call(connected);
	}

	// change internal variable
	_client_connected = connected;

}
void Byzance::_callback_binmgr_state_changed(bin_component_t comp, bin_state_t state){

	BYZANCE_DEBUG("byzance: binmgr state changed callback - comp=%d, state=%d\n", comp, state);

	ByzanceReporter::report_state(comp, state);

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

Thread::State Byzance::get_state(void){
	return _thread_byzance->get_state();
}

osPriority Byzance::get_priority(void){
	return _thread_byzance->get_priority();
}

// internal function for this class which calls user callback for higher layer
void Byzance::_restart_follows(void) {

	// if there is some Byzance procedure in progress, postpone restart
	if(BinManager::is_busy()){

		BYZANCE_INFO("byzance: _restart_follows: some byzance procedure in progress, postpone restart\n");
		ByzanceCore::restart(1);

	// byzance is ready to restart, notify user
	} else {
		BYZANCE_INFO("byzance: _restart_follows: calling user callback\n");
		if(_restart_follows_callback){
			_restart_follows_callback.call();
		}
	}
}

#endif /* TARGETS DEFINED */
