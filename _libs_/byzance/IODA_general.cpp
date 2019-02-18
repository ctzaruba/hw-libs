#include "ByzanceLogger.h"
#include "ByzanceCore.h"
#include "IODA_general.h"
#include "macros_byzance.h"

#include "extmem_config.h"
#include "intmem_config.h"
#include "ByzanceSpi.h"

/*
 * MQTT callback functions
 */
#include "MQTTCommands.h"
#include "MQTTSettings.h"
#include "MQTTInfo.h"
#include "HttpServer.h"
#include "ByzanceClient.h"
#include "ByzanceWorker.h"
#include "KeyManager.h"
#include "Confighash.h"
#include "error_codes.h"

#include "byzance_extern_declaration.h"

#include "Flash.h"
#include "ByzanceReporter.h"

#if BYZANCE_SUPPORTS_6LOWPAN
#include "LowpanBR.h"
#include "NanostackRfPhyAtmel.h"
#include "NanostackInterface.h"
#include "RFWrapper.h"
#endif

#include "mbed_config.h"
#include "EasyCellularConnection.h"
#include "CellularCommon.h"
#include "struct_defaults.h"
#include "BYZANCE_UBLOX_PPP_CellularSIM.h"

REGISTER_DEBUG(byzance);

Thread*					Byzance::_thread_byzance;

char*					Byzance::_macaddr;
ExtMem*					Byzance::_extmem;
IntMem*					Byzance::_intmem;
NetworkInterface*		Byzance::_itf;


ByzanceWorker*			worker;

ByzanceSpi*				Byzance::_spi;

bool					Byzance::_byzance_disabled;

bool					Byzance::_firmware_changed;

int						Byzance::_server_failed;
int						Byzance::_server_refused;

// zmena verze knihovny
Callback<void(char*)> 	Byzance::_firmware_changed_callback;

Callback<void(void)>	Byzance::_restart_follows_callback;

Callback<void(bool)>	Byzance::_bin_busy_callback;

time_t		Byzance::_uptime;

time_t		Byzance::_connected_time;

time_t		Byzance::_connected_counter;

uint32_t 	Byzance::_hook_cnt;

uint8_t 	Byzance::_cpu_load;

bool 		Byzance::_nwk_device_error;
bool 		Byzance::_bin_is_busy;

bool Byzance::_rgb_module_enabled=true;

RGBModule *Byzance::_rgb_module;
EventQueue Byzance::_queue;
char Byzance::_full_id[32];
time_t Byzance::_time_to_restart;
/*
 * LINK FLAGS AND CALLBACKS
 */
// connection to link layer enabled
bool						Byzance::_link_connection_enabled;

// link layer status has changed
Callback<void(nsapi_connection_status_t)> 		Byzance::_link_connection_changed_callback;


// current link layer status
nsapi_connection_status_t	Byzance::_link_status;

/*
 * CLIENT FLAGS AND CALLBACKS
 */

bool Byzance::_client_connection_enabled;

// zmena stavu pripojeni client vrstvy
Callback<void(client_status_t status)> 		Byzance::_client_connection_changed_callback;

// aktualni stav clienta
client_status_t 		Byzance::_client_status;

server_type_t			Byzance::_server_type;

bool					Byzance::_restart_pending = false;

Ticker					Byzance::_ticker;

static EasyCellularConnection *cel;

#if BYZANCE_SUPPORTS_6LOWPAN
RFWrapper *rf_phy;
LoWPANNDInterface mesh;
//static mem_stat_t heap_info;
#endif


#define THREAD_SIGNAL_NEW_MSG			0x01

#define THREAD_SIGNAL_LOCAL_UP			0x02
#define THREAD_SIGNAL_GLOBAL_UP			0x04
#define THREAD_SIGNAL_CONNECTING		0x08
#define THREAD_SIGNAL_DISCONNECTED		0x10

#define THREAD_SIGNAL_CONNECT_CLIENT	0x20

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

	ByzanceLogger::init_ISR_logger(&_queue);
	//_link_connection_enabled	= false;
	_client_connection_enabled	= false;

	_link_status				= NSAPI_STATUS_DISCONNECTED;
	_client_status 				= CLIENT_CONNECTION_STATUS_DISCONNECTED;

	_server_failed				= 0;
	_server_refused				= 0;

	Kernel::attach_idle_hook(_idle_hook_func);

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

	//ThisThread::sleep_for(500);



	// Init spolecneho SPI.
	Byzance::_spi = new ByzanceSpi(MEM_MOSI, MEM_MISO, MEM_CLK);

	/*
	 * EXTMEM INIT
	 */
	external_spiflash spi_settings;

	spi_settings.speed	 		= 42000000;
	spi_settings.manID	 		= 0x01;
	spi_settings.memType		= 0x40;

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
		__TRACE("init: extmem init OK\n");
	} else {
		__ERROR("init: extmem init ERROR\n");
		ByzanceCore::catastropic_failure();
	}

	if(Byzance::_extmem==NULL){
		__TRACE("init: JE TO NULL\n");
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
	 * Init Confighash class
	 * must be performed before configurator, keymanager, mqttmanager and binarymanager
	 */
	rc = Confighash::init(_extmem);
	if(rc){
		__ERROR("init: confighash init failed (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	/*
	 * Init configurator
	 */

	// must be attached before configurator::init
	Configurator::attach_param_changed(&_configuration_changed);

	rc = Configurator::init(_extmem);
	if(rc){
		__ERROR("init: configurator init failed (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	/*
	 * Init KeyManager
	 */
	// must be attached before keymanager::init
	KeyManager::attach_param_changed(&_configuration_changed);

	if(KeyManager::instance(_extmem)==NULL){
		__ERROR("key manager not initiased\n");
	}

	/*
	 * Init mqtt manager
	 */

	// must be attached before mqttmanager::init
	MqttManager::attach_param_changed(&_configuration_changed);

	rc = MqttManager::init(_extmem);
	if(rc){
		__ERROR("init: mqtt manager init failed (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	/*
	 * Init binary manager
	 */
	// must be attached before BinManager::init
	BinManager::attach_param_changed(&_configuration_changed);

	rc = BinManager::init(_extmem, _intmem);
	if(rc){
		__ERROR("init: binary manager init failed (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	BinManager::attach_state_changed(&_callback_binmgr_state_changed);

	/*
	 * FIX BUILD ID
	 */
	rc = BinManager::fix_build_id(get_byzance_build_id());
	if(rc>0) {

		__WARNING("init: Firmware has changed (PROBABLY PROGRAMMED VIA ST-LINK)\n");

	} else if (rc==0) {
		__WARNING("init: build id check OK\n");
	} else {
		ByzanceCore::catastropic_failure();
	}

#if BYZANCE_SUPPORTS_6LOWPAN
	/*
	 * LowpanBR - only if netsource is not lopwan and lowpanbr flag is set
	 */
	rc = Configurator::get_lowpanbr(&tmp32);
	if(rc){
		ByzanceCore::catastropic_failure();
	}

	if(tmp32){
		rc = Configurator::get_netsource(&tmp32);
		if(rc){
			ByzanceCore::catastropic_failure();
		}

		if(tmp32 != NETSOURCE_6LOWPAN){
			rf_phy = new RFWrapper();
			LowpanBR::init(&_itf,rf_phy);
		} else {
			__ERROR("invalid configuration - netsource is lowpan while lowpanbr flag set\n");
		}

	}

#endif

	/*
	 * GET FULL ID
	 */
	get_fullid(_full_id);

	/*
	 * LAUNCH flag reset and inform user about firmware change
	 */
    rc = Configurator::get_launched(&tmp32);
    if(rc){
    	ByzanceCore::catastropic_failure();
    }
	if(tmp32){
		rc = Configurator::set_launched(0);
		if(rc){
			ByzanceCore::catastropic_failure();
		}

		__WARNING("launch flag reset\n");

		_firmware_changed = true;

	} else {
		__WARNING("launch flag missing\n");
	}

	/*
	 * inform user about previous restore
	 */
    rc = Configurator::get_restored(&tmp32);
    if(rc){
    	ByzanceCore::catastropic_failure();
    }
	if(tmp32){

		// flag will be cleared automatically after reporting to Homer
		__ERROR("previous launch was unsuccessful\n");
		__ERROR("backup firmware has been automatically restored\n");

	} else {
		__WARNING("previous launch was successful\n");
	}


	// byzance thread se musi pustit az jsou vsechny operace s extmem dokoncene, neznamo proc
	__TRACE("pousti se thread_byzance\n");

	// thread zatím sežral maximálně 5440 bytu, 5.12.2016
	// todo: pořešit priority vláken
	Byzance::_thread_byzance = new Thread(osPriorityNormal2, 8192,NULL,"Byzance");
	Byzance::_thread_byzance->start(&Byzance::_thread_byzance_function);


	BinManager::attach_busy_changed(_queue.event(_bin_busy));

	_ticker.attach(_second_timer_event,1.0);//call timer event every 1s

    return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::deinit(){

	// not implemented yet

	return BYZANCE_GENERAL_ERROR;
}

bool Byzance::set_disabled(){

	if(_byzance_disabled){
		return false;
	}

	_byzance_disabled = true;
	return true;
}

bool Byzance::is_disabled(){
	return _byzance_disabled;
}

Byzance_Err_TypeDef Byzance::get_version(char *val){

	char ver[32];
	BinManager::get_version(BIN_COMPONENT_FIRMWARE, ver);

	strcpy(val, ver);

	return BYZANCE_OK;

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

Byzance_Err_TypeDef Byzance::get_reconnect(uint32_t* val){

	Configurator::get_reconnect(val);

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_encryption(uint32_t* val){

	Configurator::get_encryption(val);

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

Byzance_Err_TypeDef Byzance::get_datetime(int *tmpi){
	time_t time_utc;
		time(&time_utc);
		int temp=(int)time_utc;
		memcpy(tmpi, &temp, sizeof(temp));

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_timeoffset(int *tof){

	Configurator::get_timeoffset(tof);

	return 	BYZANCE_OK;
}


Byzance_Err_TypeDef  Byzance::get_localtime(time_t *val){
	time_t time_utc;
	time_t time_local;
	// load UTC time to variable
	time(&time_utc);
	int timeoffset=0;
	Byzance::get_timeoffset(&timeoffset);
	// calculate local time using timeoffset getter
	time_local = time_utc + (time_t)timeoffset;
	// convert localtime from timestamp to time struct
	memcpy(val, &time_local,sizeof(time_local));

	return BYZANCE_OK;

}

Byzance_Err_TypeDef Byzance::get_localtime(struct tm *p_local){

	time_t time_utc;
	time_t time_local;
	struct tm *p_temp;

	// load UTC time to variable
	time(&time_utc);
	int timeoffset=0;
	Byzance::get_timeoffset(&timeoffset);
	// calculate local time using timeoffset getter
	time_local = time_utc + (time_t)timeoffset;

	// convert localtime from timestamp to time struct
	p_temp = gmtime(&time_local);
	memcpy(p_local, p_temp, sizeof(tm));

	return BYZANCE_OK;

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
	//call get_revesion() using global namespace
	*val = ::get_revision();
	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_uptime(uint32_t* val){

	*val = _uptime;

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_connected_time(uint32_t* val){

	*val = _connected_time;

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_connected_counter(uint32_t* val){

	*val = _connected_counter;

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_full_id(char* val){
	if(_full_id){
		strcpy(val, _full_id);
		return BYZANCE_OK;
	}
	return BYZANCE_GENERAL_ERROR;
}

char* Byzance::get_full_id(){
	return _full_id;
}

Byzance_Err_TypeDef Byzance::get_supply_voltage(float* val){

	#if defined(TARGET_BYZANCE_IODAG3E)
		// PWR_MEAS
		AnalogIn	ain(PF_4);
		*val =  ain.read()*3.240*19;
	#else
		*val = 0;
	#endif

	return BYZANCE_OK;

}

Byzance_Err_TypeDef Byzance::get_vref_int(float* val){

	#if defined(TARGET_BYZANCE_IODAG3E)
		AnalogIn   vrefint(ADC_VREF);
		*val = 3.240 * vrefint.read();
	#else
		*val = 0;
	#endif

	return BYZANCE_OK;

}

Byzance_Err_TypeDef Byzance::get_core_temp(float* val){

	#if defined(TARGET_BYZANCE_IODAG3E)
		AnalogIn   tempint(ADC_TEMP);
		*val = (3.240 * tempint.read() - 0.76f) / 0.0025f + 25.0f;
	#else
		*val = 0;
	#endif

	return BYZANCE_OK;

}

int Byzance::get_server_type(){
	return _server_type;
}

void Byzance::led_module(bool state){
	_rgb_module_enabled = state;
	if(state == false && _rgb_module != NULL){	//if user want to disable module and module exists
		delete _rgb_module;	//delete it
	}
	if(state == true && _rgb_module == NULL){	//if user want to enable module a it doesnt exist
		_rgb_module = new RGBModule(LED_RED,LED_GREEN,LED_BLUE);	//create it
		_update_rgb_module();	//sync state with module
	}
}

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
 * 	vyvolání připojovací rutiny
 */
Byzance_Err_TypeDef Byzance::connect() {

	uint32_t tmp32 = 0;
	int rc = 0;

	rc = Configurator::get_netsource(&tmp32);
	if(rc){
		ByzanceCore::catastropic_failure();
	}

	_server_type = SERVER_TYPE_NORMAL;

	switch(tmp32){

		case NETSOURCE_DISABLED:
			__WARNING("network interface disabled\n");
			return BYZANCE_INVALID_INTERFACE;

#if BYZANCE_SUPPORTS_ETHERNET
		case NETSOURCE_ETHERNET:
			/*
			 * ETHERNET - CREATE INSTANCE
			 */
			if(_itf == NULL){
				_itf = new EthernetInterface();
				__DEBUG("ethernet interface created\n");
			} else {
				__DEBUG("ethernet interface already exists\n");
			}
			break;
#endif

#if BYZANCE_SUPPORTS_6LOWPAN
		case NETSOURCE_6LOWPAN:{
			rf_phy = new RFWrapper();
			char mac[] = {11,12,13,14,11,12,0xaa,0xbb};
			otp_mac_address(mac);
			rf_phy->set_mac_address((uint8_t*)mac);
			int16_t rc = mesh.initialize((NanostackRfPhyAtmel*)rf_phy);			//inicializace mesh api
			lowpan_nwk_struct nwk;
			KeyManager::instance()->get_network(0, &nwk);

			/*
			 * SHOW LOWPAN CONFIG
			 */
			__TRACE("name = \n");
			for(uint32_t i = 0; i<16; i++){
				__TRACE("%02X - (%c)\n", nwk.name[i], nwk.name[i]);
			}

			__TRACE("key = \n");
			for(uint32_t i = 0; i<16; i++){
				__TRACE("%02X\n", nwk.key[i]);
			}

			__TRACE("priority = 0x%02X\n", nwk.priority);
			__TRACE("validity = 0x%02X\n", nwk.validity);

			mesh.set_credentials(nwk.name,(uint8_t*)nwk.key);
			if(rc < 0){
				switch(rc){
				case NSAPI_ERROR_DEVICE_ERROR:
					__ERROR("lowpan mesh api error - probably hardware problem (WEXP not connected)\n");
					break;
				default:
					__ERROR("lowpan mesh api error - other error %d\n",rc);
				}
			}
			/*
			 * 6LOWPAN - CREATE MESH INSTANCE
			 */
			if(_itf == NULL){
				_itf = (NetworkInterface*)&mesh;
				__DEBUG("mesh interface created\n");
			} else {
				__DEBUG("mesh interface already exists\n");
			}
		}
			break;
#endif
		case NETSOURCE_GSM:
			if(cel == NULL){
				cel = new EasyCellularConnection();
				_itf = cel;
				__DEBUG("GSM interface created\n");
			}
			break;

#if BYZANCE_SUPPORTS_WIFI
		case NETSOURCE_WIFI:
			__ERROR("wifi not supported yet\n");
#endif

		default:

			__ERROR("unknown connection interface = %d\n", tmp32);

			return BYZANCE_LINKED_DOWN;
	}

	if(tmp32 != NETSOURCE_DISABLED){
		// inicilizace clienta
		ByzanceClient::init(Byzance::_extmem, _full_id);
		ByzanceClient::set_netsource((Netsource_t)tmp32);
		// pokud client zahodí nějakou zprávu, vyvolá se tento callback
		ByzanceClient::attach_msg_thrown(_queue.event(_client_msg_thrown));
		// nova zprava v clientovi
		ByzanceClient::attach_msg_rcvd(_queue.event(_receive_msg_event));
		// pokud se klient odpoji nebo pripoji, vyvola se tento callback
		ByzanceClient::attach_connection_change(_queue.event(_client_connection_change_event));

		//
		_itf->set_blocking(false);
		_itf->attach(_itf_status_changed_event);
		//queue link connect
		_queue.call(_link_connect_event);
	}

	/*
	 * Start webview if enabled
	 */
#if BYZANCE_SUPPORTS_HTTP
	rc = Configurator::get_webview(&tmp32);
	if(rc){
		ByzanceCore::catastropic_failure();
	}

	if(tmp32){
		__INFO("webview enabled, launching now\n");
		// inicializace HTTP serveru
		HttpServer::init(Byzance::_extmem);
	} else {
		__INFO("webview disabled\n");
	}
#endif

    return BYZANCE_OK;
}

/*
 * Byzance knihovna se odpojí od Brokeru a zastaví HTTP server
 */
Byzance_Err_TypeDef Byzance::disconnect() {
	ByzanceClient::disconnect();

#if BYZANCE_SUPPORTS_HTTP
	HttpServer::stop();
#endif

    return BYZANCE_OK;
}

NetworkInterface** Byzance::get_itf(){

	return &_itf;

}

const char* Byzance::get_imsi(){

	const char* tm = BYZANCE_UBLOX_PPP_CellularSIM::get_imsi_str();

	if(tm == NULL){
		return "000000000000000";
	}

	return tm;

}


const char* Byzance::get_iccid(){

	const char* tm = BYZANCE_UBLOX_PPP_CellularSIM::get_iccid_str();

	if(tm == NULL){
		return "0000000000000000000";
	}

	return tm;


}

const char* Byzance::get_ip_address(){

	if((_link_status == NSAPI_STATUS_LOCAL_UP) || (_link_status == NSAPI_STATUS_GLOBAL_UP)){
		return _itf->get_ip_address();
	}

	return "0.0.0.0";
}

const char* Byzance::get_mac_address(){

	if(_itf){

		return _itf->get_mac_address();
	}

	return "00:00:00:00:00:00";

}

void Byzance::attach_link_connection_changed(void (*function)(nsapi_connection_status)) {
	Byzance::_link_connection_changed_callback = callback(function);
}

void Byzance::attach_client_connection_changed(void (*function)(client_status_t)) {
	Byzance::_client_connection_changed_callback = callback(function);
}

void Byzance::attach_firmware_changed(void (*function)(char*)) {
	Byzance::_firmware_changed_callback = callback(function);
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
	// todo: implement
}

void Byzance::restart_postpone(time_t sec) {
	__TRACE("request to postpone restart for %d sec\n", sec);
	_restart_event(sec);
}

time_t Byzance::restart_pending() {
	return _time_to_restart;
}

void Byzance::attach_restart_follows(void (*function)(void)) {
	_restart_follows_callback = callback(function);
}

void Byzance::attach_bin_busy(void (*function)(bool)) {
	_bin_busy_callback = callback(function);
}

void Byzance::feed_watchdog(){
	Watchdog::instance()->service();
}

void Byzance::_thread_byzance_function() {

	static struct_message	*msg;
	int rc = 0;
	uint32_t tmp32 = 0;

	osEvent evt;

	__DEBUG("thread has been launched\n");

	/*
	 * Call firmware changed user callback
	 */
	if(_firmware_changed){

		__WARNING("firmware changed callback\n");

		char ver[16];

		rc = Byzance::get_version(ver);
		if(!rc){

			__WARNING("calling firmware changed callback\n");

			if(_firmware_changed_callback){
				_firmware_changed_callback.call(ver);
			}
		}

		_firmware_changed = 0;
	}

	if(_rgb_module_enabled){	//if RGBModule should be used
		led_module(true);		//init and sync it
	}
	MQTTCommands::attach_blink(_queue.event(_mqtt_blink_event));	//attach blink function
	MQTTCommands::attach_restart(_queue.event(_restart_event));
	_queue.call_every(500,feed_watchdog);		//feed the dog every 500 ms
	_queue.call_every(50,BinManager::yield);	//yield the BinManager every 50 ms

	_queue.dispatch_forever();					//dispatch the queue
}

void Byzance::_second_timer_event(){

	/*
	 * Calculate CPU usage
	 */
	if(_hook_cnt>MAX_HOOK){
		_hook_cnt=MAX_HOOK;
	}
	_cpu_load = 100 - (uint8_t)((_hook_cnt*100)/MAX_HOOK);
	_hook_cnt = 0;

	//increment uptime and connected time reset counter in the case when is not subscribed
	_uptime++;
	if(_client_status == CLIENT_CONNECTION_STATUS_SUBSCRIBED){
			_connected_time++;
	}else{
			_connected_time = 0;
	}

	//check restart
	if(_restart_pending){
		if(_time_to_restart){
			_time_to_restart--;
		}
		if(_time_to_restart == 0){
			_do_restart();
		}
	}
}

/*
 * Klient z nějakého důvodu zahodil zprávu
 */
void Byzance::_client_msg_thrown(uint32_t code){
	__ERROR("client thrown away incomming message for some reason (code=%d)\n", code);
}

void Byzance::_itf_status_changed_event(nsapi_event_t evt, intptr_t i){
	__TRACE("dispatch _itf_status_changed_event = %d int = %d\n",evt,i);
	if(evt == NSAPI_EVENT_CONNECTION_STATUS_CHANGE){
		switch(i){
			case NSAPI_STATUS_LOCAL_UP:
				__WARNING("***** EVENT = local up\n");
				_queue.call(_link_up_event);	//queue link up event
				break;

			case NSAPI_STATUS_GLOBAL_UP:
				__WARNING("***** EVENT = global up\n");
				_queue.call(_link_up_event);	//queue link up event
				break;

			case NSAPI_STATUS_DISCONNECTED:
				__WARNING("***** EVENT = disconnected\n");
				_queue.call(_link_down_event);	//queue link down event
				// after link disconnection, switch to normal server and reset counters
				_server_type	= SERVER_TYPE_NORMAL;
				_server_failed		= 0;
				_server_refused		= 0;
				BinManager::set_busy(BIN_COMPONENT_BUFFER,false);
				BinManager::upload_stop(true);
				break;

			case NSAPI_STATUS_CONNECTING:
				__WARNING("***** EVENT = connecting\n");	//do nothing
				break;

			default:
				__WARNING("***** EVENT = UNKNOWN\n");
		}

		_link_status = (nsapi_connection_status)i;
		_update_rgb_module();
		// callback for user
		if(_link_connection_changed_callback){
			_link_connection_changed_callback.call(_link_status);
		}
	}else{
		switch(evt){
		case CellularDeviceReady:
			__TRACE("CellularDeviceReady\n");
			break;
		case CellularSIMStatusChanged:
			__TRACE("CellularSIMStatusChanged\n");
			break;
		case CellularRegistrationStatusChanged:
			__TRACE("CellularRegistrationStatusChanged\n");
			break;
		case CellularRegistrationTypeChanged:
			__TRACE("CellularRegistrationTypeChanged\n");
			break;
		case CellularCellIDChanged:
			__TRACE("CellularCellIDChanged\n");
			break;
		case CellularRadioAccessTechnologyChanged:
			__TRACE("CellularRadioAccessTechnologyChanged\n");
			break;
		}
	}

}

void Byzance::_configuration_changed(void){

	Confighash::update_confighash();

}

void Byzance::_client_connection_change_event(client_status_t status){
	__TRACE("client status updated from %d to %d\n", _client_status, status);
	_client_status = status;

	uint32_t reconnect = 0;
	int rc = 0;

	rc = Configurator::get_reconnect(&reconnect);
	// acquire failed -> assign to default
	if(rc!=CONFIG_OK){
		// convert from seconds to milliseconds
		reconnect = DEFAULTS_CONF_RECONNECT * 1000;
		__DEBUG("config reconnect read failed -> set to default = %d (ms)\n");
	}

	// convert from seconds to milliseconds
	reconnect*=1000;

	if(status == CLIENT_CONNECTION_STATUS_DISCONNECTED){
		__DEBUG("client connection change - NOW DISCONNECTED\n");
		// no need to report disconnect event because there is no possibility to deliver it
		if(BinManager::upload_running()){
			__WARNING("upload was running -> stopped\n");
			BinManager::upload_stop();
		}
		ByzanceClient::disconnect();
		__DEBUG("disconnect procedure done\n");

	} else if(status == CLIENT_CONNECTION_STATUS_CONNECTING){
		__DEBUG("client is connecting\n");

	} else if (status == CLIENT_CONNECTION_STATUS_CONNECTED){
		__DEBUG("client connection change - NOW CONNECTED\n");
		_server_failed	= 0;
		_server_refused	= 0;

	} else if(status == CLIENT_CONNECTION_STATUS_SUBSCRIBED){
		__DEBUG("client connection change - NOW SUBSCRIBED\n");

		uint32_t	confighash = 0;
		uint32_t	restored = 0;
		struct_resetsource		reset_source;
		memset(&reset_source, 0, sizeof(reset_source));

		Confighash::get_confighash(&confighash);

		// report only during first connection
		if(_connected_counter == 0){

			Configurator::get_restored(&restored);

			// clear restored flag from flash and keep only in RAM
			if(restored){
				Configurator::set_restored(0);
			}

			// flag is automatically cleared from flash and kept only in RAM
			Watchdog::instance()->get_reset_source(&reset_source);

		}

		//report to homer that client is connected
		ByzanceReporter::report(REPORT_EVENT_WELCOME, confighash, restored, &reset_source, _connected_counter);

		_connected_counter++;

	} else if (status == CLIENT_CONNECTION_STATUS_REFUSED){
		__DEBUG("client connection change - NOW REFUSED\n");

		_server_refused++;

		__DEBUG("refused counter = %d/%d\n", _server_refused, SERVER_RETRY_REFUSE);

		__DEBUG("new connection is postponed for %d msec\n", reconnect);
		_queue.call_in(reconnect, _client_connect_event);

	} else if (status == CLIENT_CONNECTION_STATUS_FAILED){
		if(_link_status == NSAPI_STATUS_GLOBAL_UP || _link_status == NSAPI_STATUS_LOCAL_UP){
			_server_failed++;

			if(_server_type == SERVER_TYPE_NORMAL){
				__WARNING("client connect failed %d/%d\n", _server_failed, SERVER_RETRY_NORMAL);
			} else {
				__WARNING("client connect failed %d/%d\n", _server_failed, SERVER_RETRY_BACKUP);
			}
				BinManager::set_busy(BIN_COMPONENT_BUFFER,false);
				BinManager::upload_stop(true);
			__WARNING("queuing connect event for %d msec\n", reconnect);

			_queue.call_in(reconnect, _client_connect_event);
		}
	}

	_update_rgb_module();
	if(_client_connection_changed_callback){
		_client_connection_changed_callback.call(_client_status);
	}
}

void Byzance::_callback_binmgr_state_changed(bin_component_t comp, bin_state_t state){

	char buff[16];

	// "translate" from enum to string and save to buffer
	BinManager::name_state(state, buff);

	__DEBUG("binmgr state changed callback - comp=%d, state=%s\n", comp, buff);
	ByzanceReporter::report_state(comp, buff);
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

bool Byzance::is_connected_link(void){

	if((_link_status==NSAPI_STATUS_LOCAL_UP)||(_link_status==NSAPI_STATUS_GLOBAL_UP)){
		return true;
	}

    return false;

}

bool Byzance::is_connected_client(void){

	if(_client_status==CLIENT_CONNECTION_STATUS_SUBSCRIBED){
		return true;
	}

	return false;

}

void Byzance::_bin_busy(bool busy){
	__TRACE("****** BIN_BUSY CALLED *********\n");
	_bin_is_busy = busy;
	_update_rgb_module();
	if(_bin_busy_callback){
		_bin_busy_callback.call(busy);
	}
}

void Byzance::_update_rgb_module(){
	if(_rgb_module == NULL){
		return;
	}
	if(_nwk_device_error){
		_rgb_module->set(LED_COLOR_ORANGE,0b1001001000000);
		return;
	}
	if(_bin_is_busy){
		_rgb_module->set(LED_COLOR_WHITE,0b1000000000000);
		return;
	}
	if(_link_status == NSAPI_STATUS_LOCAL_UP || _link_status == NSAPI_STATUS_GLOBAL_UP){
		if(_client_status == CLIENT_CONNECTION_STATUS_SUBSCRIBED){
			_rgb_module->set(LED_COLOR_GREEN,0b1000000000000);
		}else if(_client_status == CLIENT_CONNECTION_STATUS_REFUSED){
			_rgb_module->set(LED_COLOR_ORANGE,0b1001000000000);
		}else if(_client_status == CLIENT_CONNECTION_STATUS_CONNECTING){
			//do not change blinking state while connecting
		}else{
			_rgb_module->set(LED_COLOR_GREEN,0b1001000000000);
		}
	}else{
		_rgb_module->set(LED_COLOR_GREEN,0b1001001000000);
	}
}

void Byzance::_receive_msg_event(){
	__TRACE("dispatching _receive_msg_event\n");
	if(_client_status==CLIENT_CONNECTION_STATUS_SUBSCRIBED ||  _client_status==CLIENT_CONNECTION_STATUS_CONNECTED){
		struct_message* msg;
		do{
			msg = ByzanceClient::get_message();
			if(msg != NULL){
				/*
				 * Tady se zpracovává zpráva určená Yodovi
				 * prefix topic fullid je useknuty
				 */

				// fixme bez wait + debug hlasky to chcipa pri prenosu binark z hpomera na yodu
				__TRACE("pred workerem\n");
				//BYZANCE_TRACE("topic=%s\n", msg.topic.c_str());

				worker->process(msg);
				ByzanceClient::delete_incomming_msg(msg);
				__TRACE("po workeru\n");
			}
			// Feed the dog.
			Watchdog::instance()->service();

		} while(msg != NULL);
	}
}

void Byzance::_client_connect_event(){
	__DEBUG("dispatching _client_connect_event\n");
	__DEBUG("_client_status = %d\n", _client_status);

	if((_client_status == CLIENT_CONNECTION_STATUS_DISCONNECTED) || (_client_status == CLIENT_CONNECTION_STATUS_FAILED) || (_client_status == CLIENT_CONNECTION_STATUS_REFUSED)) {
		__DEBUG("CLIENT is not connected yet\n");
		worker = ByzanceWorker::init();
		ByzanceWorker::init_itf(_itf);

		Watchdog::instance()->service();		// Feed the dog.

		mqtt_credentials	credentials;
		MqttManager::get_credentials(&credentials);

		mqtt_connection		connection;

		// switch from normal to backup server
		if(_server_type == SERVER_TYPE_NORMAL){
			if(_server_failed >= SERVER_RETRY_NORMAL){
				__ERROR("switching server from normal to backup\n");
				_server_type=SERVER_TYPE_BACKUP;
				_server_failed	= 0;
				_server_refused = 0;
			}

		// switch from backup to normal server
		} else {
			if(_server_failed >= SERVER_RETRY_BACKUP){
				__ERROR("switching server from backup to normal\n");
				_server_type=SERVER_TYPE_NORMAL;
				_server_failed	= 0;
				_server_refused = 0;
			}
		}
		// switch between normal and backup server if client connection failed
		/*
		if(_server_failed>=3) {
			// switch normal -> backup
			if(_server_type==SERVER_TYPE_NORMAL){
				_server_type=SERVER_TYPE_BACKUP;
			// switch backup -> normal
			} else {
				_server_type=SERVER_TYPE_NORMAL;
			}
			_server_failed	= 0;
			_server_refused = 0;
		}
		*/
		// switch between normal and backup server if client connection has been refused
		if(_server_refused>=SERVER_RETRY_REFUSE) {
			// switch normal -> backup
			if(_server_type==SERVER_TYPE_NORMAL){
				_server_type=SERVER_TYPE_BACKUP;
				_server_refused=0;
				__WARNING("switching from normal to backup server\n");
			}
			// client is connected to backup and was refused-> stay on backup and try it forever
		}

		if(_server_type == SERVER_TYPE_NORMAL){
			__TRACE("loading normal mqtt connection informations\n");
			MqttManager::get_connection(MQTT_NORMAL, &connection);
			__WARNING("connecting to NORMAL mqtt broker\n");
		} else {
			__WARNING("loading backup mqtt connection informations\n");
			MqttManager::get_connection(MQTT_BACKUP, &connection);
			__WARNING("connecting to BACKUP mqtt broker\n");
		}

		ByzanceClient::connect(&connection, &credentials);

		__WARNING("connection procedure done\n");

		Watchdog::instance()->service();		// Feed the dog.
	}
}

void Byzance::_link_up_event(){
	_nwk_device_error = false;
	_update_rgb_module();
	int rc;
	uint32_t tmp32;
	__TRACE("dispatching _link_up_event\n");
	__WARNING("interface ip = %s\n", _itf->get_ip_address());
	__INFO("interface mac = %s\n", _itf->get_mac_address());

#if BYZANCE_SUPPORTS_6LOWPAN
	//setting up dns client for lowpan
	rc = Configurator::get_netsource(&tmp32);
	if(rc){
		__ERROR("error getting netsource\n");
	}else if(tmp32 == NETSOURCE_6LOWPAN){
		//get ipv6 border router address
		char d[64];
		if(mesh.getRouterIpAddress(d,sizeof(d))){
			__TRACE("adding DNS server %s\n",d);
			SocketAddress dns;
			dns.set_ip_address(d);
			_itf->add_dns_server(dns);	//add it as DNS server
		}else{
			__ERROR("error getting BR IP - connection by hostname wont be possible\n");
		}
	}
#endif

	// pointery na ethernet se predaji poddruzenym sluzbam
	// sluzby se v dalsim kroku nastartuji
	ByzanceClient::init_itf(Byzance::_itf);

#if BYZANCE_SUPPORTS_HTTP
	rc = Configurator::get_webview(&tmp32);
	if(rc){
		ByzanceCore::catastropic_failure();
	}
	if(tmp32){
		// inicializace HTTP serveru
		HttpServer::init_itf(Byzance::_itf);
		HttpServer::run();
	}
#endif
	__TRACE("queue _client_connect_event\n");
	_queue.call(_client_connect_event);
}

void Byzance::_link_down_event(){
	_queue.call(_link_connect_event);
	__TRACE("link down event");
}

void Byzance::_link_connect_event(){
	Watchdog::instance()->service();		// Feed the dog.
	__DEBUG("LINK connecting\n");

	int rc = _itf->connect();
	if(rc == NSAPI_ERROR_DEVICE_ERROR){		//on device error
		__ERROR("network device error\n");
		_nwk_device_error = true;
		_update_rgb_module();
	}
	if(!rc){
		__WARNING("itf connect returned %d\n",rc);
	} else {
		__TRACE("itf connect returned %d\n",rc);
	}
	// Feed the dog.
	Watchdog::instance()->service();
}

void Byzance::_mqtt_blink_event(){
	if(_rgb_module == NULL){
		return;
	}
	static int counter = 0;
	__TRACE("counter is %d\n",counter);
	switch(counter){
	case 0:
		_rgb_module->set(LED_COLOR_RED);
		counter++;
		_queue.call_in(200,_mqtt_blink_event);
		break;
	case 1:
		_rgb_module->set(LED_COLOR_GREEN);
		counter++;
		_queue.call_in(200,_mqtt_blink_event);
		break;
	case 2:
		_rgb_module->set(LED_COLOR_BLUE);
		counter++;
		_queue.call_in(200,_mqtt_blink_event);
		break;
	default:
		_update_rgb_module();
		counter=0;
	}
}

void Byzance::_restart_event(time_t time){
	if(time > _time_to_restart){
		_time_to_restart = time;
	}
	_restart_pending = true;
	//__TRACE("_restart_function called\n");
}

void Byzance::_do_restart(){
	// if there is some Byzance procedure in progress, postpone restart
	if(BinManager::is_busy()){
		//__WARNING("_restart_follows: some byzance procedure in progress, postpone restart\n");
		_restart_event(1);
	// byzance is ready to restart, notify user
	} else {
		//__INFO("_restart_follows: calling user callback\n");
		if(_restart_follows_callback){
			_restart_follows_callback.call();
		}
	}
	if(_time_to_restart == 0){	//if _time_to_restart was not changed
		HAL_NVIC_SystemReset();
	}
}

void Byzance::_idle_hook_func(){
	_hook_cnt++;
}

uint8_t Byzance::get_cpuload(){
	return _cpu_load;
}

bool Byzance::is_restart_pending(){
	return _restart_pending;
}
