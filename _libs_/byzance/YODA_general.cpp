#if defined(TARGET_BYZANCE_YODAG2) || \
    defined(TARGET_BYZANCE_YODAG3E)

#include "ByzanceLogger.h"
#include "ByzanceCore.h"
#include "YODA_general.h"
#include "ByzanceMacros.h"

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
#include "YODA_HttpServer.h"
#include "MqttBuffer.h"
#include "ByzanceClient.h"
#include "ByzanceWorker.h"

#include "error_codes.h"

#include "ESP8266.h"

#include "MsgIdGenerator.h"

#include "enum_trusted.h"

#include "byzance_extern_declaration.h"

#include "Flash.h"

Thread*					Byzance::_thread_byzance;

char*					Byzance::_macaddr;
ExtMem*					Byzance::_extmem;
IntMem*					Byzance::_intmem;
EthernetInterface*		Byzance::_eth;

char*					ByzanceCore::_fullID;
//fixme dodelat zase navazani protokolu na dalsi veci
Sender*					ByzanceCore::_sender;
ByzanceWorker*			worker;
ESP8266*				Byzance::_wifi;

Watchdog*				Byzance::_wd;
ByzanceSpi*				Byzance::_spi;

struct_config_yoda		Byzance::_config;

// pokud zapnu link connection, tak se automaticky bude linková a clientová vrstva pokouset pripojit k internetu
bool					Byzance::_link_connection_enabled;
bool					Byzance::_link_connected;
bool					Byzance::_client_connected;

// used for backup procedure
uint32_t 				Byzance::_backup_index;  	// current part
uint32_t 				Byzance::_backup_counter;	// number of all parts

// zmena stavu pripojeni linkove vrstvy (ETH/WIFI)
Callback<void(bool)> 	Byzance::_link_connection_changed_callback;

// zmena stavu pripojeni MQTT vrstvy
Callback<void(bool)> 	Byzance::_client_connection_changed_callback;

// zmena stavu byzance knihovny
Callback<void(State_t)> Byzance::_byzance_state_changed_callback;

Callback<void(void)>	Byzance::_restart_follows_callback;

#define THREAD_SIGNAL_NEW_MSG	0x01

Byzance_Err_TypeDef Byzance::init(){

	int rc = 0;

	struct_binary tmp_bin;
	struct_clean(&tmp_bin, sizeof(struct_binary));

	ByzanceCore::state = STATE_RUNNING;

	_link_connection_enabled	= false;
	_link_connected				= false;
	_client_connected			= false;

	ByzanceCore::hook_attach();
	ByzanceCore::ticker_init();

	ByzanceCore::attach_restart_follows(&_restart_follows);

	// TODO potom vyhodit,
	// slouzi k vyrobe frekvence pro ethernetovy budic
	//HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);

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

	// Led Module init
    LedModule::init();
    LedModule::start(50);
    LedModule::set(LED_ID_SYS, LED_CODE_DISCONNECTED);

	// New watchdog instance
	Byzance::_wd = new Watchdog();

	// Init spolecneho SPI.
	Byzance::_spi = new ByzanceSpi(MEM_MOSI, MEM_MISO, MEM_CLK);


	/*
	 * EXTMEM INIT
	 */
	external_spiflash spi_settings;
	spi_settings.speed	 		= 5250000;
	spi_settings.manID	 		= 0x20;
	spi_settings.memType		= 0xBA;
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

	Flash::init(_extmem);

	/*
	 * LOAD CONFIG
	 */
	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_yoda));
	if(rc){
		BYZANCE_ERROR("byzance: init: Extmem read error, catastrophic failure (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	/*
	 * CHECK IF FIRMWARE BUILD_ID IS CORRECT OR HAS UNEXPECTLY CHANGED
	 */
	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &tmp_bin, sizeof(struct_binary));
	if(rc){
		BYZANCE_ERROR("byzance: init: Extmem read error, catastrophic failure (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	// check if BUILD_ID of running program is the same as in flash
	if((strcmp(get_byzance_build_id(), tmp_bin.build_id)) != 0){

		// Build ID nejsou sodna, nakopiruju si ID beziciho programu
		BYZANCE_WARNING("byzance: init: Firmware has changed (PROBABLY PROGRAMMED VIA ST-LINK)\n");
		BYZANCE_DEBUG("byzance: init: previous id = %s\n", tmp_bin.build_id);

		tmp_bin.version_name	= '?';
		tmp_bin.version_major	= 0;
		tmp_bin.version_minor	= 0;
		tmp_bin.version_patch	= 0;
		tmp_bin.size 			= INTMEM_SIZEOF_FIRMWARE;
		tmp_bin.crc 			= 0;
		tmp_bin.timestamp 		= 0;
		strncpy(tmp_bin.build_id, get_byzance_build_id(), BINARY_BUILD_ID_MAX_LENGTH - 1);
		strcpy(tmp_bin.name, "ST-LINK FIRMWARE");
		tmp_bin.valid = 1;

		BYZANCE_DEBUG("byzance: init: new firmware info:\n");
		show_binary(&tmp_bin);

		// save changes
		rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &tmp_bin, sizeof(struct_binary));
		if(rc){
			BYZANCE_ERROR("byzance: init: extmem write error, catastrophic failure (code=%d)\n", rc);
			ByzanceCore::catastropic_failure();
		}

		// REMOVE 'TRUSTED' STATUS
		BYZANCE_DEBUG("Removing 'trusted' status\n");
		_config.trusted = TRUSTED_NONE;
		rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_yoda));
		if(rc){
			BYZANCE_ERROR("byzance: init: extmem write error, catastrophic failure (code=%d)\n", rc);
			ByzanceCore::catastropic_failure();
		}
	} else {
		BYZANCE_INFO("byzance: init: build ID check OK (%s)\n", get_byzance_build_id());
	}

	/*
	 * CREATE BACKUP IF MISSING
	 */
	struct_clean(&tmp_bin, sizeof(struct_binary));
	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &tmp_bin, sizeof(struct_binary));
	if(rc){
		BYZANCE_ERROR("byzance: init: extmem read error, catastrophic failure (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	// backup file is invalid
	// doesn't matter if autobackup is on or off,
	// it's still better to have backup than nothing
	// cannot be done in bootloader, because firmware file must be unpacked and run
	// to check if BUILD_ID wasn't unexpectly changed
	if(!tmp_bin.valid){

		BYZANCE_WARNING("byzance: init: backup is invalid, starting procedure\n", rc);

		ByzanceCore::state = STATE_BACKUP_PREPARE;
		rc = backup_firmware_prepare(_extmem);
		if(rc==0){
			BYZANCE_WARNING("byzance: init: already backed up\n");
			ByzanceCore::state = STATE_RUNNING;

		} else if (rc<0){
			BYZANCE_ERROR("byzance: init: backup fail %d\n", rc);
			ByzanceCore::state = STATE_RUNNING;

		} else {

			_backup_index 	= 0;
			_backup_counter = rc;

			ByzanceCore::state = STATE_BACKUP_PERFORM;

			// report to Homer
			_start_backup();

			// backup is performed later in byzance thread

		}

	} else {
		BYZANCE_INFO("byzance: init: backup is valid\n");
	}


	/*
	 * Init interni flash pameti
	 */
	Byzance::_intmem->init();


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

	/*
	 * GET FULL ID
	 */
	static char full_id[32];
	get_fullid(full_id);
	ByzanceCore::_fullID = full_id;

	MsgIdGenerator::init();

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
	if(_config.launched){
		_config.launched = 0;
		_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_yoda));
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

/*
 * Byzance knihovna se připojí k Brokeru a pustí HTTP server
 */
Byzance_Err_TypeDef Byzance::connect() {

	/*
	 * Zjisti netsource (odkud budeme primarne tahat internet)
	 */
	//Byzance::_netsource = (Netsource_t)config.netsource;

	if(_config.netsource == NETSOURCE_UNKNOWN){

		BYZANCE_ERROR("byzance: nezname rozhrani pro internet\n");

		return BYZANCE_LINKED_DOWN;

	} else if(_config.netsource == NETSOURCE_ETHERNET){
		/*
		 * ETHERNET - CREATE INSTANCE
		 */
		if(_eth == NULL){
			_eth = new EthernetInterface();
			BYZANCE_DEBUG("byzance: ethernet created\n");
		} else {
			BYZANCE_DEBUG("byzance: ethernet already existing\n");
		}

	}

#if defined(TARGET_BYZANCE_YODAG2)
	 else if(_config.netsource == NETSOURCE_WIFI){
		/*
		 * WIFI - CREATE INSTANCE
		 */
		if(_wifi == NULL){
			_wifi->init(ByzanceCore::_fullID, 921600);
			BYZANCE_DEBUG("byzance: wifi created\n");
		} else {
			BYZANCE_DEBUG("byzance: wifi already existing\n");
		}
	}
#endif

	// inicilizace clienta
	ByzanceClient::init(Byzance::_extmem, ByzanceCore::_fullID);
	ByzanceClient::set_netsource((Netsource_t)_config.netsource);
	// pokud client zahodí nějakou zprávu, vyvolá se tento callback
	ByzanceClient::attach_msg_thrown(&_client_msg_thrown);
	// nova zprava v clientovi
	ByzanceClient::attach_msg_rcvd(&_client_msg_rcvd);
	// pokud se klient odpoji nebo pripoji, vyvola se tento callback
	ByzanceClient::attach_connection_change(&_client_connection_change);

	// inicializace HTTP serveru
	YODAHttpServer::init(Byzance::_extmem);
	YODAHttpServer::set_netsource((Netsource_t)_config.netsource);

	// zapne pripojovaci flag
	// samotne pripojeni probehne v Byzance threadu
	_link_connection_enabled = 1;

    return BYZANCE_OK;
}

const char* Byzance::get_alias(){
	return _config.alias;
}

const char* Byzance::get_ip_address(){
	if(_link_connected){
		if(_config.netsource==NETSOURCE_ETHERNET){
			return _eth->get_ip_address();
		}

		#if defined(TARGET_BYZANCE_YODAG2)
		else if(_config.netsource==NETSOURCE_WIFI){
			return _wifi->get_ip_address();
		}
		#endif
	}
	return "0.0.0.0";
}

const char* Byzance::get_mac_address(){
	if(_link_connected){
		if(_config.netsource==NETSOURCE_ETHERNET){
			return _eth->get_mac_address();
		} else if(_config.netsource==NETSOURCE_WIFI){
			// todo: implement
			//return _wifi->get_mac_address();
		}
	}
	return "00:00:00:00:00:00";
}

bool Byzance::get_trusted(){
	if(_config.trusted == TRUSTED_VERIFIED){
		return true;
	}

	return false;
}

const char* Byzance::get_full_id(){
	return ByzanceCore::_fullID;
}

time_t Byzance::get_timeoffset(){
	return _config.timeoffset;
}

float Byzance::supply_voltage(){
	#if defined(TARGET_BYZANCE_YODAG2)
		return 0;
	#elif defined(TARGET_BYZANCE_YODAG3E)
		// PWR_MEAS
		AnalogIn	ain(PF_4);
		return ain.read()*54.55;
	#endif
}


/*
 * Byzance knihovna se odpojí od Brokeru a zastaví HTTP server
 */
Byzance_Err_TypeDef Byzance::disconnect() {
	ByzanceClient::disconnect();
	YODAHttpServer::stop();
    return BYZANCE_OK;
}

void Byzance::restart_postpone(time_t sec) {
	BYZANCE_DEBUG("byzance: request to postpone restart for %d sec\n", sec);
	ByzanceCore::restart(sec);
}

time_t Byzance::restart_pending() {
	BYZANCE_DEBUG("byzance: restart_pending returns %d sec\n", ByzanceCore::restart_pending);
	return ByzanceCore::restart_pending;
}

void Byzance::led_module(bool state){
	if(state){
		LedModule::start(50);
	} else {
		LedModule::stop();
	}
}

void Byzance::_thread_byzance_function() {

	static uint32_t			buffer_filled;
	static message_struct	msg;
	static uint8_t			cntr;
	int rc = 0;

	State_t		previous_state = STATE_RUNNING;

	while(true) {

		/*
		 * Handle some processes like
		 * - automatic backup create
		 */
		_byzance_processes();

		/*
		 * State changed callback
		 */
		if(previous_state!=ByzanceCore::state){
			if(_byzance_state_changed_callback){
				_byzance_state_changed_callback(ByzanceCore::state);
			}
			previous_state=ByzanceCore::state;
		}

		/*
		 * LED module
		 */
		if(ByzanceCore::state != STATE_RUNNING){
#if defined(TARGET_BYZANCE_YODAG2)
			LedModule::set(LED_ID_SYS, LED_CODE_UPLOADING);
#elif defined(TARGET_BYZANCE_YODAG3E)
			LedModule::set(LED_ID_RGB, LED_COLOR_UPLOADING, LED_CODE_UPLOADING);
#endif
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
				 * INICIALIZUJU ETHERNET
				 *
				 **************************************/
				if(_config.netsource == NETSOURCE_ETHERNET){
					BYZANCE_INFO("byzance: bude se pouzivat ETHERNET\n");

					/*
					 * ETHERNET - CONNECT
					 */
					BYZANCE_DEBUG("byzance: ethernet connecting\n");
					rc = _eth->connect();
					BYZANCE_DEBUG("byzance: connect probehl\n");
					//wait_ms(100);
					if(!rc){
						BYZANCE_WARNING("byzance: ethernet is connected\n");
						_link_connected = 1;

						BYZANCE_LOG("byzance: ethernet ip = %s\n", _eth->get_ip_address());
						BYZANCE_INFO("byzance: ethernet mac = %s\n", _eth->get_mac_address());

						// pointery na ethernet se predaji poddruzenym sluzbam
						// sluzby se v dalsim kroku nastartuji
						ByzanceClient::init_eth(Byzance::_eth);
						YODAHttpServer::init_eth(Byzance::_eth);

					} else {
						BYZANCE_WARNING("byzance: ethernet connect failed (err=%d)\n", rc);
						/*
						BYZANCE_DEBUG("byzance: ethernet disconnecting\n");
						rc2 = _eth->disconnect();
						if(rc2){
							BYZANCE_DEBUG("byzance: ethernet disconnect failed (err=%d)\n", rc2);
							wait_ms(100);
						}
						Byzance::_wd->service();		// Feed the dog.
						*/
					}

				/**************************************
				 *
				 * INICIALIZUJU WIFI
				 *
				 **************************************/
				}

#if defined(TARGET_BYZANCE_YODAG2)
				else if(_config.netsource == NETSOURCE_WIFI){
					BYZANCE_INFO("byzance: bude se pouzivat WIFI\n");

					// load wifi credentials
					struct_wifi_credentials credentials;
					_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_CREDENTIALS, &credentials, sizeof(struct_wifi_credentials));
					BYZANCE_INFO("byzance: wifi credentials: ssid=%s, pass=%s\n", credentials.ssid, credentials.pass);

					/*
					 * WIFI - CONNECT
					 */
					BYZANCE_DEBUG("byzance: wifi connecting\n");
					rc = _wifi->connect(&credentials);
					if(!rc){
						BYZANCE_WARNING("byzance: wifi is connected\n");
						_link_connected = true;


						/*
						 * Detect if module has changed
						 */
						struct_wifi_module module_saved;
						_extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &module_saved, sizeof(struct_wifi_module));

						struct_wifi_module module_current;
						struct_clean(&module_current, sizeof(struct_wifi_module));
						ESP8266::get_module_info(&module_current);

						rc = struct_compare(&module_saved, &module_current, sizeof(struct_wifi_module));
						if(rc){
							BYZANCE_INFO("byzance: wifi module has changed\n");

							BYZANCE_DEBUG("byzance: wifi mac address = %s\n", module_current.mac);
							BYZANCE_DEBUG("byzance: wifi firmware = %c%02X.%02X.%02X\n", module_current.firmware_name, module_current.firmware_major, module_current.firmware_minor, module_current.firmware_patch);
							BYZANCE_DEBUG("byzance: wifi ESPID = 0x%08X\n", module_current.espid);
							BYZANCE_DEBUG("byzance: wifi FLASHID = 0x%08X\n", module_current.flashid);
							BYZANCE_DEBUG("byzance: wifi FLASHSIZE = %d B\n", module_current.flashsize);
							BYZANCE_DEBUG("byzance: wifi FLASHSPEED = %d Hz\n", module_current.flashspeed);

							_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_WIFI_MODULE, &module_current, sizeof(struct_wifi_module));
						}

						BYZANCE_LOG("byzance: wifi ip = %s\n", _wifi->get_ip_address());

						// pointery na ethernet se predaji poddruzenym sluzbam
						// sluzby se v dalsim kroku nastartuji
						ByzanceClient::init_wifi(Byzance::_wifi);
						YODAHttpServer::init_wifi(Byzance::_wifi);

					} else {
						BYZANCE_WARNING("byzance: wifi connect failed (err=%d)\n", rc);
					}
				}
#endif

				/*
				 * pripojilo se to, inicializujeme zbytek
				 */
				if(_link_connected){
					worker = ByzanceWorker::init(_extmem, _intmem, &_config);
					ByzanceWorker::init_eth(_eth);

#if defined(TARGET_BYZANCE_YODAG2)
					ByzanceWorker::init_wifi(_wifi);
#endif
					ByzanceWorker::attach_state_changed(&_callback_worker_state_changed);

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

					YODAHttpServer::run();

					Byzance::_wd->service();		// Feed the dog.

					/*
					 * CALLBACK FOR USER
					 */
					if(_link_connection_changed_callback){
						_link_connection_changed_callback.call(true);
					}

					// update binary trusted status
					if(_config.trusted==TRUSTED_NONE){
						BYZANCE_ERROR("byzance: writing TRUSTED\n");
						_config.trusted = TRUSTED_CONNECTED;
						_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_yoda));
						BYZANCE_WARNING("byzance: binary trusted status updated to 'CONNECTED'\n");
					}
				}
			}
		}

		if(!_link_connected){
			BYZANCE_TRACE("byzance: link is not connected yet\n");
			continue;
		}

		/*
		 * sem se program dostane pouze pokud je linková vrstva spojená
		 */

		// make binary verified and begin backup procedure if there is no backup
		if(_config.trusted!=TRUSTED_VERIFIED){

			if(ByzanceCore::uptime>_config.backuptime){
				_config.trusted = TRUSTED_VERIFIED;
				BYZANCE_ERROR("byzance: writing VERIFIED because uptime > %d\n", _config.backuptime);
				_extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_CONFIGURATION, &_config, sizeof(struct_config_yoda));
				BYZANCE_WARNING("byzance: binary trusted status updated to 'VERIFIED'\n");

				/*
				 * Pokud se zálohovací proces pustil už v init funkci, tzn. žádná záloha nebyla vytvořena,
				 * nyní probíhá a není třeba jej znovu pouštět.
				 */
				if(ByzanceCore::state != STATE_BACKUP_PERFORM) {

					if(_config.autobackup){
						/*
						 * BACKUP PROCEDURE
						 */
						struct_binary tmp_bin;
						struct_clean(&tmp_bin, sizeof(struct_binary));

						// backup is not valid
						// or current file is not backed up
						// -> do backup
						if((!tmp_bin.valid)||(strcmp(tmp_bin.build_id, get_byzance_build_id())!=0)){

							BYZANCE_WARNING("byzance: backup is invalid, starting procedure\n", rc);

							ByzanceCore::state = STATE_BACKUP_PREPARE;
							rc = backup_firmware_prepare(_extmem);
							if(rc==0){
								BYZANCE_WARNING("byzance: already backed up\n");
								ByzanceCore::state = STATE_RUNNING;

							} else if (rc<0){
								BYZANCE_ERROR("byzance: backup fail %d\n", rc);
								ByzanceCore::state = STATE_RUNNING;

							} else {

								_backup_index 	= 0;
								_backup_counter = rc;

								ByzanceCore::state = STATE_BACKUP_PERFORM;

								// report to Homer
								_start_backup();

							}

						} else {
							BYZANCE_INFO("byzance: backup is valid\n");
						}

					// autobackup is off -> no backup is performed
					} else {
						BYZANCE_WARNING("byzance: autobackup is off -> no backup is performed\n");
					}

				} else {
					BYZANCE_WARNING("byzance: backup already in progress from init\n");
				}
			}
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
					rc = ByzanceClient::get_message(DEVTYPE_YODA, &msg);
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
			if(ByzanceCore::state!=STATE_RUNNING){
				worker->yield();
			}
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

		Byzance::_wd->service();	// Feed the dog.

	}
}

void Byzance::_start_backup(){

	/*
	 * Documentation
	 * https://wiki.byzance.cz/wiki/doku.php?id=yoda:topic_report#autobackup
	 */

	// odchozí data budou typu JSON objekt
	picojson::object json_object_outcomming;

 	json_object_outcomming["type"]	= picojson::value("report");
	json_object_outcomming["phase"] = picojson::value("start");
	if(_config.autobackup){
		json_object_outcomming["autobackup"] = picojson::value(true);
	} else {
		json_object_outcomming["autobackup"] = picojson::value(false);
	}

	struct_binary tmp_bin;
	struct_clean(&tmp_bin, sizeof(struct_binary));

	uint32_t rc = 0;

	// load current build ID. Using get_byzance_build_id causes problems for some reason
	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &tmp_bin, sizeof(struct_binary));
	if(rc){
		BYZANCE_ERROR("byzance: _start_backup: Extmem read error, catastrophic failure (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	json_object_outcomming["build_id"] = picojson::value(tmp_bin.build_id);

	string response = picojson::value(json_object_outcomming).serialize();

	message_struct msg_out;
	msg_out.topic.assign("report_out/backup");
	msg_out.payload.assign(response);

	ByzanceClient::send_message(DEVTYPE_YODA, &msg_out);
	BYZANCE_TRACE("byzance: backup start reported to Homer\n");
}

void Byzance::_finish_backup(){

	/*
	 * Documentation
	 * https://wiki.byzance.cz/wiki/doku.php?id=yoda:topic_report#autobackup
	 */

	// odchozí data budou typu JSON objekt
	picojson::object json_object_outcomming;

	json_object_outcomming["type"]	= picojson::value("report");
	json_object_outcomming["phase"] = picojson::value("done");
	if(_config.autobackup){
		json_object_outcomming["autobackup"] = picojson::value(true);
	} else {
		json_object_outcomming["autobackup"] = picojson::value(false);
	}

	struct_binary tmp_bin;
	struct_clean(&tmp_bin, sizeof(struct_binary));

	uint32_t rc = 0;

	// load current build ID. Using get_byzance_build_id causes problems for some reason
	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &tmp_bin, sizeof(struct_binary));
	if(rc){
		BYZANCE_ERROR("byzance: _finish_backup: Extmem read error, catastrophic failure (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	json_object_outcomming["build_id"] = picojson::value(tmp_bin.build_id);

	string response = picojson::value(json_object_outcomming).serialize();

	message_struct msg_out;
	msg_out.topic.assign("report_out/backup");
	msg_out.payload.assign(response);

	ByzanceClient::send_message(DEVTYPE_YODA, &msg_out);
	BYZANCE_TRACE("byzance: backup end reported to Homer\n");

}

void Byzance::_byzance_processes(){

	int rc = 0;

	/*
	 * PERFORM BACKUP PROCEDURE
	 */
	if(ByzanceCore::state == STATE_BACKUP_PERFORM){

		// backup required part
		if(_backup_index<_backup_counter){

			rc = backup_firmware_process(_extmem, _intmem, _backup_index);
			if(rc){

				// stop backup procedure and inform user
				ByzanceCore::state = STATE_RUNNING;
				BYZANCE_ERROR("processes: backup procedure failed during step %d/%d\n", _backup_index, _backup_counter);

			} else {
				BYZANCE_DEBUG("processes: backup step %d/%d successful\n", _backup_index, _backup_counter);
				_backup_index++;
			}

		}

		// backup is finished, switch to finish procedure
		if(_backup_index==_backup_counter){
			ByzanceCore::state = STATE_BACKUP_FINISH;
			BYZANCE_WARNING("processes: backup done, switching to backup finish\n");
		}

		// when autobackup is disabled during backup process,
		// backup process is stopped
		if(!_config.autobackup){
			ByzanceCore::state = STATE_RUNNING;
			BYZANCE_WARNING("processes: backup process has been stopped because autobackup has been disabled\n");
		}
	}

	/*
	 * FINISH BACKUP PROCEDURE
	 */
	if(ByzanceCore::state == STATE_BACKUP_FINISH){

		rc = backup_firmware_finish(_extmem);
		if(rc){
			BYZANCE_ERROR("processes: backup finish fail = %d\n", rc);
		} else {
			BYZANCE_WARNING("processes: backup finish OK\n");
		}

		// switch to normal mode
		ByzanceCore::state = STATE_RUNNING;

		_finish_backup();
	}
}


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
	 * vloží se do něho messageId, response
	 */
	if(msg!=NULL){
		char rc;

		// u tohoto callbacku jsou všechny zprávy typu odpověď a jsou to errory
		json_object_outcomming["type"] = picojson::value("response");
		json_object_outcomming["status"] = picojson::value("error");

		rc = ByzanceJson::validate(msg, json_data_incomming);
		if(rc){
			BYZANCE_ERROR("byzance: json invalid (error=%d)\n", rc);
			json_object_outcomming["error"] = picojson::value("invalid json");
			json_object_outcomming["error_code"] = picojson::value((double)rc);
		} else {
			BYZANCE_TRACE("byzance: json ok\n");

			// vložím od ochozího jsonu stejný messageId, jako je příchozí messageId
			json_object_outcomming["messageId"] = picojson::value(json_data_incomming.get("messageId").get<string>().c_str());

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
		json_object_outcomming["type"] = picojson::value("report");
		json_object_outcomming["deviceId"] = picojson::value(pcFullID);
		json_object_outcomming["state"] = picojson::value("connected");

		// generate msgId label
		uint32_t msgid = 0;
		MsgIdGenerator::generate(&msgid);
		char buffer[10];
		sprintf(buffer, "%u", (unsigned int)msgid);
		json_object_outcomming["messageId"] = picojson::value(buffer);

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

		// vyrobí JSON s povinnýma labelama
		picojson::object json_object_outcomming;
		json_object_outcomming["type"] = picojson::value("report");
		json_object_outcomming["state"] = picojson::value("ready");

		// generate msgId label
		uint32_t msgid = 0;
		MsgIdGenerator::generate(&msgid);
		char buffer[10];
		sprintf(buffer, "%u", (unsigned int)msgid);
		json_object_outcomming["messageId"] = picojson::value(buffer);

		// serializuje a odešle do brokeru
		string str = picojson::value(json_object_outcomming).serialize();

		message_struct 	msg;
		msg.topic+="report_out/state";
		msg.payload = str;

		ByzanceClient::send_message(DEVTYPE_YODA, &msg);

	} else {
		BYZANCE_WARNING("byzance: client connection change - NOW DISCONNECTED\n");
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

void Byzance::_callback_worker_state_changed(WorkerState_t state){
	BYZANCE_TRACE("byzance: worker state=%d\n", state);

	// tu se přetypuje worker state na globání byzance state
	switch(state){
	case(WORKER_STATE_NONE):
		ByzanceCore::state = STATE_RUNNING;
		break;
	case(WORKER_STATE_COMMANDS_ERASE):
		ByzanceCore::state = STATE_BUFFER_ERASE;
		break;
	case(WORKER_STATE_COMMANDS_UPLOAD):
		ByzanceCore::state = STATE_BUFFER_UPLOAD;
		break;
	}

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

void Byzance::attach_link_connection_changed(void (*function)(bool)) {
	Byzance::_link_connection_changed_callback = callback(function);
}

void Byzance::attach_client_connection_changed(void (*function)(bool)) {
	Byzance::_client_connection_changed_callback = callback(function);
}

void Byzance::attach_byzance_state_changed(void (*function)(State_t)) {
	Byzance::_byzance_state_changed_callback = callback(function);
}

void Byzance::attach_restart_follows(void (*function)(void)) {
	_restart_follows_callback = callback(function);
}

// internal function for this class which calls user callback for higher layer
void Byzance::_restart_follows(void) {

	// if there is some Byzance procedure in progress, postpone restart
	if(ByzanceCore::state!=STATE_RUNNING){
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

#endif /* TARGET_BYZANCE_YODAG2 */
