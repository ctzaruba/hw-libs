#include "LowpanBR.h"


//#include "ByzanceLogger.h"

border_router_setup_s br_setup = {
	    0xaabb,     /**< Link layer PAN-ID, accepts only < 0xfffe.  */
	    0xface,     /**< Defines 802.15.4 short address. If the value is <0xfffe it indicates that GP16 is activated. */
	    4,     		/**< ZigBeeIP uses always 2. */
	    "aaaabbbbccccddd",         /**< Network ID 16-bytes, will be used at beacon payload. */
	    {0xfd,0x00,0x0d,0xB8,0x0f,0xf1,0x00,0x00},    /**< Define ND default prefix, ABRO, DODAG ID, GP address. */
	    180,        /**< Define ND router lifetime in seconds, recommend value 180+. */
	    0      		/**< ND ABRO version number (0 when starting a new ND setup). */
};
dodag_config_t dodag_config = {
	    1,      /**< Path Control Size limits number of DAO parents. Possible values are 0-7, meaning 1-8 parents.(This also has an Authentication flag 0x10 – the “SEC”, but we don’t support that, and 4 reserved flags, so it is just the 3-bit PCS field). */
	    12,  	/**< RPL Trickle DIOIntervalDoublings, recommended value 12. */
	    9,    	/**< RPL Trickle DIOIntervalMin, recommended value 9. */
	    3,      /**< RPL Trickle DIORedundancyConstant, recommended value 3. */
	    2048,  	/**< RPL MaxRankIncrease, recommended value 2048. */
	    128,  	/**< RPL MinHopRankIncrease, recommended value 128. */
	    1,      /**< Objective code point, recommended value 1. */
	    64,    	/**< Default lifetime for RPL routes, expressed in lifetime units. */
	    60    	/**< Defines the unit used to express route lifetimes, in seconds. */
};

uint8_t dodag_id[16];
int8_t LowpanBR::_lowpanif;
BR_state LowpanBR::_state=BR_NOT_INITIASED;
int8_t LowpanBR::_br_tasklet_id=-1;
Callback<void(const message_struct *)> LowpanBR::_rx_callback;

void LowpanBR::init(){
	net_init_core();
	_lowpanif = LowpanBR::_rf_interface_init();
	printf("registering\n");
	_state = BR_WAITING_FOR_INIT;
	eventOS_event_handler_create(LowpanBR::_init,ARM_LIB_TASKLET_INIT_EVENT);
}

void LowpanBR::_init(arm_event_s *event){
	arm_library_event_type_e event_type;
	event_type = (arm_library_event_type_e)event->event_type;

	switch(event_type){
	case ARM_LIB_NWK_INTERFACE_EVENT:
		printf("trace: nwk iface event\n");
		_parse_nwk_event(event);
		break;

	case APPLICATION_EVENT:
		printf("trace: app event\n");
		break;

	case ARM_LIB_TASKLET_INIT_EVENT:
		_br_tasklet_id = event->receiver;
		printf("trace: init event\n");
		LowpanBR::_lowpan_init();
		break;
	case ARM_LIB_SYSTEM_TIMER_EVENT:
		printf("trace: timer event\n");
		if (event->event_id == 9) {
			arm_print_routing_table();
			arm_print_neigh_cache();
			eventOS_event_timer_request(9, ARM_LIB_SYSTEM_TIMER_EVENT, _br_tasklet_id, 20000);
		}
		break;
	}
}

int8_t LowpanBR::_rf_interface_init(void)
{
    char phy_name[] = "mesh0";
    int8_t rfid = -1;
    int8_t rf_phy_device_register_id = rf_device_register();
    printf("rf dev id %d\n",rf_phy_device_register_id);
    if (rf_phy_device_register_id >= 0) {
        mac_description_storage_size_t storage_sizes;
        storage_sizes.device_decription_table_size = 32;
        storage_sizes.key_description_table_size = 3;
        storage_sizes.key_lookup_size = 1;
        storage_sizes.key_usage_size = 3;
        mac_api_t *api;
        if (!api) {
            api = ns_sw_mac_create(rf_phy_device_register_id, &storage_sizes);
        }
        rfid = arm_nwk_interface_lowpan_init(api, phy_name);
        printf("info: rf iface id: %d\n",rfid);
    }

    return rfid;
}

void LowpanBR::_lowpan_init(){
	int8_t ret;
	ret = arm_nwk_interface_configure_6lowpan_bootstrap_set(_lowpanif,NET_6LOWPAN_BORDER_ROUTER,NET_6LOWPAN_ND_WITH_MLE);
	printf("info: lowpan1 init ret: %d\n",ret);
	ret = arm_nwk_link_layer_security_mode(_lowpanif, NET_SEC_MODE_PANA_LINK_SECURITY, 5, &psk_key_info);
	printf("info: lowpan2 init ret: %d\n",ret);
	link_layer_address_s mac_par;
	arm_nwk_mac_address_read(_lowpanif, &mac_par);
	br_setup.mac_panid=mac_par.mac_long[6]<<8|mac_par.mac_long[7];
	br_setup.mac_short_adr=mac_par.mac_long[6]<<8|mac_par.mac_long[7];
	ret = arm_nwk_6lowpan_border_router_init(_lowpanif,&br_setup);
	printf("info: lowpan3 init ret: %d\n",ret);
	memcpy(dodag_id, br_setup.lowpan_nd_prefix, 8);
	memcpy(&dodag_id[8], gp16_address_suffix, 6);
	dodag_id[14] = mac_par.mac_long[6];//(mac_par.mac_short >> 8);
	dodag_id[15] = mac_par.mac_long[7];
	ret = arm_nwk_6lowpan_border_router_context_update(_lowpanif, ((1 << 4) | 0x03), 128, 0xffff, dodag_id);
	printf("info: lowpan4 init ret: %d\n",ret);
	ret = arm_nwk_6lowpan_rpl_dodag_init(_lowpanif,dodag_id,&dodag_config,1,RPL_GROUNDED | BR_DODAG_MOP_NON_STORING | RPL_DODAG_PREF(0));
	printf("info: lowpan5 init ret: %d\n",ret);
	ret = arm_nwk_6lowpan_rpl_dodag_prefix_update(_lowpanif, dodag_id,64, RPL_PREFIX_ROUTER_ADDRESS_FLAG, 0xffffffff);
	printf("info: lowpan10 init ret: %d\n",ret);
	ret = arm_nwk_6lowpan_rpl_dodag_route_update(_lowpanif, dodag_id,0, 0, 0xffffffff);
	printf("info: lowpan11 init ret: %d\n",ret);
	ret = arm_tls_add_psk_key(pana_key,1);
	printf("info: lowpan6 init ret: %d\n",ret);
	ret = arm_pana_server_library_init(_lowpanif, NET_TLS_PSK_CIPHER, pana_key, 120);
	printf("info: lowpan7 init ret: %d\n",ret);
	ret = arm_nwk_set_channel_list(_lowpanif, &chan_list);
	printf("info: lowpan8 init ret: %d\n",ret);
	arm_nwk_interface_configure_ipv6_bootstrap_set(_lowpanif, NET_IPV6_BOOTSTRAP_STATIC, br_setup.lowpan_nd_prefix);
	ret = arm_nwk_interface_up(_lowpanif);
	printf("info: lowpan9 init ret: %d\n",ret);
}

void LowpanBR::_parse_nwk_event(arm_event_s *event){
	arm_nwk_interface_status_type_e nwk_stat=(arm_nwk_interface_status_type_e)event->event_data;
	int8_t ret;
	switch(nwk_stat){
	case ARM_NWK_BOOTSTRAP_READY:
		ret = arm_nwk_6lowpan_rpl_dodag_start(_lowpanif);
		printf("info: dodag start ret: %d\n",ret);
		socket_open(SOCKET_UDP,UDP_DATA_PORT,LowpanBR::_data_io_cb);
		socket_open(SOCKET_UDP,UDP_SERVICE_PORT,LowpanBR::_service_io_cb);
		_state = BR_READY;
		printf("info: bootstrap ready\n");
		//eventOS_event_timer_request(9, ARM_LIB_SYSTEM_TIMER_EVENT, _br_tasklet_id, 20000);
		break;
	default:
		_state = BR_BOOTSTRAP_FAILED;
		printf("info: nwk event %d\n",nwk_stat);
	}

}

void LowpanBR::_service_io_cb(void *ev){
	socket_callback_t *sc = (socket_callback_t*)ev;
	switch(sc->event_type){
	case SOCKET_TX_DONE:
		printf("info: transmit service done\n");
		break;
	case SOCKET_DATA:
		printf("info: service packet recieved\n");
		if(_rx_callback){
			printf("info: calling RX callback\n");
		}
		break;
	default:
		printf("info: other service io event %d\n",sc->event_type);
	}
}

void LowpanBR::_data_io_cb(void *ev){
	socket_callback_t *sc = (socket_callback_t*)ev;
	switch(sc->event_type){
	case SOCKET_TX_DONE:
		printf("info: trasmit data done\n");
		break;
	case SOCKET_DATA:
		printf("info: data packet recieved\n");
		if(_rx_callback){
			message_struct msg;
			printf("info: calling RX callback\n");
			_rx_callback.call(&msg);
		}
		break;
	default:
		printf("info: other data io event %d\n",sc->event_type);
	}
}

void LowpanBR::set_rx_callback(void (*function)(const message_struct * msg)){
	_rx_callback = callback(function);
};

void LowpanBR::_backhaul_driver_init(void (*backhaul_driver_status_cb)(uint8_t, int8_t))
{
	uint8_t mac[6]={0xfe,0xaa,0xbc,0x23,0x12,0xb7};
    //_backhaul_if = arm_tun_phy_device_register(mac, backhaul_driver_status_cb);

}

