#include "MqttManager.h"

ExtMem*			MqttManager::_extmem;

int MqttManager::init(ExtMem* extmem){

	int rc = 0;

	_extmem	= extmem;

	// load structs
	/*
	struct_mqtt _connection_normal;
	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &connection, sizeof(struct_mqtt));
	if(rc){
		BYZANCE_ERROR("byzance: init: extmem read error, catastrophic failure (code=%d)\n", rc);
		ByzanceCore::catastropic_failure();
	}
	*/

	//rc = set_defaults();
	if(rc>0){
		MQTTMANAGER_WARNING("mqttmgr: init: some component set to default\n");
	} else if (rc<0){
		MQTTMANAGER_ERROR("mqttmgr: init: some component set to default error\n");
	}

  // show structs

	return 0;
}
