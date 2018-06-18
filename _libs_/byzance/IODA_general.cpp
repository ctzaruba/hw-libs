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
#include "MqttBuffer.h"
#include "ByzanceClient.h"
#include "ByzanceWorker.h"
#include "KeyManager.h"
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
#include "GSMInterface.h"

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

uint32_t 	Byzance::_hook_cnt;

uint8_t 	Byzance::_cpu_load;

bool 		Byzance::_nwk_device_error;

bool Byzance::_rgb_module_enabled=true;

RGBModule *Byzance::_rgb_module;
EventQueue Byzance::_queue;
char Byzance::_full_id[32];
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

Timeout 				Byzance::_postponed_connection_timeout;

int						Byzance::_restart_event_id;

bool					Byzance::_restart_pending = false;

Ticker					Byzance::_ticker;

static GSMInterface *cel;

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

	//_link_connection_enabled	= false;
	_client_connection_enabled	= false;

	_link_status				= NSAPI_STATUS_DISCONNECTED;
	_client_status 				= CLIENT_CONNECTION_STATUS_DISCONNECTED;

	_server_failed				= 0;
	_server_refused				= 0;

	Thread::attach_idle_hook(_idle_hook_func);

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

	Thread::wait(500);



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
	 * Init configurator
	 */
	rc = Configurator::init(_extmem);
	if(rc){
		__ERROR("init: configurator init failed (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	/*
	 * Init configurator
	 */
	if(KeyManager::instance(_extmem)==NULL){
		__ERROR("key manager not initiased\n");
	}

	/*
	 * Init mqtt manager
	 */
	rc = MqttManager::init(_extmem);
	if(rc){
		__ERROR("init: mqtt manager init failed (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}

	/*
	 * Init binary manager
	 */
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


	// byzance thread se musi pustit az jsou vsechny operace s extmem dokoncene, neznamo proc
	__TRACE("pousti se thread_byzance\n");

	// thread zatím sežral maximálně 5440 bytu, 5.12.2016
	// todo: pořešit priority vláken
	Byzance::_thread_byzance = new Thread(osPriorityNormal2, 8192,NULL,"Byzance");
	Byzance::_thread_byzance->start(&Byzance::_thread_byzance_function);


	BinManager::attach_busy_changed(_queue.event(_bin_busy));

	_ticker.attach(_second_timer_event,1.0);//_queue.call_every(1000,_second_timer_event);	//call timer event every 1s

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

Byzance_Err_TypeDef Byzance::get_webview(uint32_t *val){

	Configurator::get_webview(val);

	return BYZANCE_OK;
}


Byzance_Err_TypeDef Byzance::get_webport(uint32_t *val){

	Configurator::get_webport(val);

	return BYZANCE_OK;
}

Byzance_Err_TypeDef Byzance::get_timeoffset(int* val){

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

	/*
	uint32_t tmp32 = 0;
	tmp32 = get_revision();
	memcpy(val, &tmp32, sizeof(uint32_t));
	*/
	// TODO: implement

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

char* Byzance::get_full_id(){
	return _full_id;
	// todo: implement

	//return BYZANCE_OK;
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
			//ns_hal_init(NULL, 15920,  NULL,&heap_info);	//inicializace RAM
			rf_phy = new RFWrapper();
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

			__ERROR("key = \n");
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
				cel = new GSMInterface();
				//cel->set_sim_pin("1741");
				//cel->set_credentials("TM",NULL,NULL);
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

	if(tmp32){
		// inicilizace clienta
		ByzanceClient::init(Byzance::_extmem, _full_id);
		ByzanceClient::set_netsource((Netsource_t)tmp32);

		// pokud client zahodí nějakou zprávu, vyvolá se tento callback
		ByzanceClient::attach_msg_thrown(&_client_msg_thrown);
		// nova zprava v clientovi
		ByzanceClient::attach_msg_rcvd(&_client_msg_rcvd);
		// pokud se klient odpoji nebo pripoji, vyvola se tento callback
		ByzanceClient::attach_connection_change(&_client_connection_change);

		// zapne pripojovaci flag
		// samotne pripojeni probehne v Byzance threadu
		//_link_connection_enabled = 1;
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

	_itf->set_blocking(false);
	_itf->attach(&itf_status_changed);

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
	__ERROR("request to postpone restart for %d sec\n", sec);
	_restart_event(sec);
}

time_t Byzance::restart_pending() {
	__ERROR("usupported\n");
}

void Byzance::attach_restart_follows(void (*function)(void)) {
	_restart_follows_callback = callback(function);
}

void Byzance::attach_bin_busy(void (*function)(bool)) {
	_bin_busy_callback = callback(function);
}

void Byzance::_thread_byzance_function() {

	static message_struct	*msg;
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

	if(_rgb_module_enabled){	//if RGBModule shoue be used
		_rgb_module = new RGBModule(LED_RED,LED_GREEN,LED_BLUE);
		_update_rgb_module();	//sync state with module
	}
	MQTTCommands::attach_blink(_queue.event(_mqtt_blink_event));	//attach blink function
	MQTTCommands::attach_restart(_queue.event(_restart_event));

	while(true) {
		BinManager::yield();	//service BinManager
		_queue.dispatch(100);	//service events
		Thread::yield();		//yield the thread
	}

}

void Byzance::_second_timer_event(){
	Watchdog::instance()->service();
	/*
	 * Calculate CPU usage
	 */
	if(_hook_cnt>MAX_HOOK){
		_hook_cnt=MAX_HOOK;
	}

	_cpu_load = 100 - (uint8_t)((_hook_cnt*100)/MAX_HOOK);
	//_cpu_load=100-cpu_load;

	_hook_cnt = 0;

	_uptime++;

	/*
	 * Solve pending restart
	 *//*
	if(restart_pending){

		restart_sec--;

		if(restart_sec){
			__WARNING("restart will follow in %d sec\n", restart_sec);
		} else {

			// notify user that restart will follow
			if(_restart_follows_callback){
				_restart_follows_callback.call();
			}

			// in callback user could increment restart time
			// check again if happened so or restart should follow
			if(!restart_sec){
				__WARNING("restarting right now\n");
				// wait to write previous warning
				Thread::wait(10);
				HAL_NVIC_SystemReset();
			} else {
				__WARNING("restart time has been incremented to %d sec\n", restart_sec);
			}
		}
	}*/
	if(_client_status == CLIENT_CONNECTION_STATUS_SUBSCRIBED){
		_connected_time++;
	}

}

/*
 * Klient z nějakého důvodu zahodil zprávu
 */
void Byzance::_client_msg_thrown(uint32_t code){
	__ERROR("client thrown away incomming message for some reason (code=%d)\n", code);
}

/*
 * Klient přijal novou zprávu
 */
void Byzance::_client_msg_rcvd(void){
	__ERROR("requesting _receive_msg_event\n");
	_queue.call(_receive_msg_event);//_thread_byzance->signal_set(THREAD_SIGNAL_NEW_MSG);
}

void Byzance::_itf_status_changed_event(nsapi_event_t evt, intptr_t i){
	__ERROR("dispatch _itf_status_changed_event\n");
	switch(i){
		case NSAPI_STATUS_LOCAL_UP:
			__WARNING("***** EVENT = local up\n");
			_queue.call(_link_up_event);
			//_thread_byzance->signal_set(THREAD_SIGNAL_LOCAL_UP);
			break;

		case NSAPI_STATUS_GLOBAL_UP:
			__WARNING("***** EVENT = global up\n");
			_queue.call(_link_up_event);
			//_thread_byzance->signal_set(THREAD_SIGNAL_GLOBAL_UP);
			break;

		case NSAPI_STATUS_DISCONNECTED:
			__WARNING("***** EVENT = disconnected\n");
			_queue.call(_link_down_event);
			//_thread_byzance->signal_set(THREAD_SIGNAL_DISCONNECTED);

			// after link disconnection, switch to normal server and reset counters
			_server_type	= SERVER_TYPE_NORMAL;
			_server_failed		= 0;
			_server_refused		= 0;

			break;

		case NSAPI_STATUS_CONNECTING:
			__WARNING("***** EVENT = connecting\n");
			//_thread_byzance->signal_set(THREAD_SIGNAL_CONNECTING);
			break;

		default:

			__WARNING("***** EVENT = UNKNOWN\n");
	}

	_link_status = (nsapi_connection_status)i;

	// callback for user
	if(_link_connection_changed_callback){
		_link_connection_changed_callback.call(_link_status);
	}
	_update_rgb_module();
}

/*
 * Zmena pripojeni v linkove vrstve
 */
void Byzance::itf_status_changed(nsapi_event_t evt, intptr_t i){
	__ERROR("queue _itf_status_changed_event\n");
	_queue.call(_itf_status_changed_event,evt,i);
}


void Byzance::_client_connection_change_event(client_status_t status){
	__ERROR("dispatching _client_connection_change_event\n");
	__DEBUG("client status updated from %d to %d\n", _client_status, status);
	_client_status = status;

	// CALLBACK FOR USER
	if(_client_connection_changed_callback){
		_client_connection_changed_callback.call(_client_status);
	}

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

		/*
		 * REPORT TO HOMER THAT CLIENT IS READY
		 */
		__DEBUG("client connection change - NOW SUBSCRIBED\n");

		ByzanceReporter::report(REPORT_EVENT_WELCOME);

	} else if (status == CLIENT_CONNECTION_STATUS_REFUSED){

		__DEBUG("client connection change - NOW REFUSED\n");

		_server_refused++;

		__DEBUG("refused counter = %d\n", _server_refused);

		__DEBUG("new connection is postponed for %d sec\n", POSTPONE_CONNECTION_SECONDS);
		_postponed_connection_timeout.attach(&Byzance::_postponed_connection_function, POSTPONE_CONNECTION_SECONDS);

	} else if (status == CLIENT_CONNECTION_STATUS_FAILED){

		__DEBUG("client connection change - NOW FAILED\n");

		_server_failed++;

		__DEBUG("failed counter = %d\n", _server_failed);

		__TRACE("setting signal THREAD_SIGNAL_CONNECT_CLIENT\n");
		//_thread_byzance->signal_set(THREAD_SIGNAL_CONNECT_CLIENT);
		__ERROR("queue _client_connect_event\n");
		_queue.call(_client_connect_event);

	}
	_update_rgb_module();
}
/*
 * Zmena pripojeni v MQTT clientu
 */
void Byzance::_client_connection_change(client_status_t status){
	__ERROR("queue _client_connection_change_event\n");
	_queue.call(_client_connection_change_event,status);
}

void Byzance::_postponed_connection_function(){
	__TRACE("setting signal THREAD_SIGNAL_CONNECT_CLIENT\n");
	__ERROR("queue _client_connect_event\n");
	_queue.call(_client_connect_event);
	//_thread_byzance->signal_set(THREAD_SIGNAL_CONNECT_CLIENT);
}

void Byzance::_callback_binmgr_state_changed(bin_component_t comp, bin_state_t state){

	__DEBUG("binmgr state changed callback - comp=%d, state=%d\n", comp, state);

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

bool Byzance::get_connected_link(void){
	return _link_connected;
}

void Byzance::_bin_busy(bool busy){

	__ERROR("****** BIN_BUSY CALLED *********\n");

	if(_bin_busy_callback){
		_bin_busy_callback.call(busy);
	}
}

void Byzance::_update_rgb_module(){
	if(_rgb_module == NULL){
		return;
	}
	if(_nwk_device_error){
		_rgb_module->set(LED_COLOR_ORANGE,0b1100);
		return;
	}
	if(_link_status == NSAPI_STATUS_LOCAL_UP || _link_status == NSAPI_STATUS_GLOBAL_UP){
		if(_client_status == CLIENT_CONNECTION_STATUS_SUBSCRIBED){
			_rgb_module->set(LED_COLOR_GREEN,0b11000000000000000000);
		}else{
			_rgb_module->set(LED_COLOR_GREEN,0b11001100000000000000);
		}
	}else{
		_rgb_module->set(LED_COLOR_GREEN,0b11001100110000000000);
	}
}

void Byzance::_receive_msg_event(){
	__ERROR("dispatching _receive_msg_event\n");
	if(_client_status==CLIENT_CONNECTION_STATUS_SUBSCRIBED){
		message_struct* msg;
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
	__ERROR("dispatching _client_connect_event\n");
	__DEBUG("signal CONNECT_CLIENT found\n");

	__DEBUG("_client_status = %d\n", _client_status);
	int rc;
	uint32_t tmp32;
	if((_client_status == CLIENT_CONNECTION_STATUS_DISCONNECTED) || (_client_status == CLIENT_CONNECTION_STATUS_FAILED) || (_client_status == CLIENT_CONNECTION_STATUS_REFUSED)) {

		//
		__DEBUG("CLIENT is not connected yet\n");

		worker = ByzanceWorker::init();
		ByzanceWorker::init_itf(_itf);

		Watchdog::instance()->service();		// Feed the dog.

		mqtt_credentials	credentials;
		MqttManager::get_credentials(&credentials);

		mqtt_connection		connection;

		// switch between normal and backup server if client connection failed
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

		// switch between normal and backup server if client connection has been refused
		if(_server_refused>=3) {

			// switch normal -> backup
			if(_server_type==SERVER_TYPE_NORMAL){
				_server_type=SERVER_TYPE_BACKUP;

				_server_refused=0;
			}

			// client is connected to backup and was refused-> stay on backup and try it forever

		}

		if(_server_type == SERVER_TYPE_NORMAL){
			__TRACE("loading normal mqtt connection informations\n");
			MqttManager::get_connection(MQTT_NORMAL, &connection);
			__ERROR("connecting to NORMAL mqtt broker\n");
		} else {
			__WARNING("loading backup mqtt connection informations\n");
			MqttManager::get_connection(MQTT_BACKUP, &connection);
			__ERROR("connecting to BACKUP mqtt broker\n");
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
	__ERROR("dispatching _link_up_event\n");
	__DEBUG("interface is connected (signal set)\n");
	//_link_connected = 1;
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
	__ERROR("queue _client_connect_event\n");
	_queue.call(_client_connect_event);
}

void Byzance::_link_down_event(){
	_queue.call(_link_connect_event);
	__ERROR("link down event");
}

void Byzance::_link_connect_event(){
	Watchdog::instance()->service();		// Feed the dog.
	__DEBUG("LINK connecting\n");
	int rc = _itf->connect();
	__ERROR("itf connect returned %d\n",rc);
	if(rc == NSAPI_ERROR_DEVICE_ERROR){
		_nwk_device_error = true;
		_update_rgb_module();
	}
	if(!rc){

	} else {

	}
	// Feed the dog.
	Watchdog::instance()->service();
}



void Byzance::_mqtt_blink_event(){
	if(_rgb_module == NULL){
		return;
	}
	static int counter = 0;
	__ERROR("counter is %d\n",counter);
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
	_restart_pending = true;
	__ERROR("_restart_function called\n");
	if(_restart_event_id){		//cancel restart
		_queue.cancel(_restart_event_id);
	}
	_restart_event_id = _queue.call_in(time*1000,_do_restart);
}

void Byzance::_do_restart(){
	// if there is some Byzance procedure in progress, postpone restart
	volatile int this_event = _restart_event_id;
	if(BinManager::is_busy()){
		__ERROR("_restart_follows: some byzance procedure in progress, postpone restart\n");
		_restart_event_id = _queue.call_in(1000,_do_restart);
	// byzance is ready to restart, notify user
	} else {
		__INFO("_restart_follows: calling user callback\n");
		if(_restart_follows_callback){
			_restart_follows_callback.call();
		}
	}
	if(this_event == _restart_event_id){	//event id was not changed during callback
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
