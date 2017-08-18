#include "MqttManager.h"

ExtMem*			MqttManager::_extmem;

struct_mqtt		MqttManager::_connection_normal;
struct_mqtt		MqttManager::_connection_backup;

int MqttManager::init(ExtMem* extmem){

	int rc = 0;

	_extmem	= extmem;

	// load structs
	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &_connection_normal, sizeof(struct_mqtt));
	if(rc){
		MQTTMANAGER_ERROR("mqttmgr: init: extmem read error (code=%d)\n", rc);
		return MQTTMGR_ERROR_MEMORY;
	}

	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &_connection_backup, sizeof(struct_mqtt));
	if(rc){
		MQTTMANAGER_ERROR("mqttmgr: init: extmem read error (code=%d)\n", rc);
		return MQTTMGR_ERROR_MEMORY;
	}

	rc = set_defaults();
	if(rc>0){
		MQTTMANAGER_WARNING("mqttmgr: init: some component set to default\n");
	} else if (rc<0){
		MQTTMANAGER_ERROR("mqttmgr: init: some component set to default error\n");
	}

	// show structs

	return 0;
}

int MqttManager::get_hostname(mqtt_type_t type, char* val){

}

int MqttManager::get_port(mqtt_type_t type, uint32_t* val){

}

int MqttManager::get_username(mqtt_type_t type, char* val){

}

int MqttManager::get_password(mqtt_type_t type, char* val){

}

int MqttManager::set_hostname(mqtt_type_t type, char* val){

}

int MqttManager::set_port(mqtt_type_t type, uint32_t* val){

}

int MqttManager::set_username(mqtt_type_t type, char* val){

}

int MqttManager::set_password(mqtt_type_t type, char* val){

}

int MqttManager::set_defaults(bool forced){

	int rc		= 0;
	int ret		= 0;

	return ret;
}

