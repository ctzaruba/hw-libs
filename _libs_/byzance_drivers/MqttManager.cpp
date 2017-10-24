#include "MqttManager.h"

ExtMem*			MqttManager::_extmem;

struct_mqtt		MqttManager::_connection_normal;
struct_mqtt		MqttManager::_connection_backup;

bool 			MqttManager::_initialised = false;

MQTTMANAGER_MUTEX_DEFINITION_C;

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

	_initialised = true;

	return MQTTMGR_OK;
}

int MqttManager::get_hostname(mqtt_type_t type, char* val, uint32_t ms){

	MQTTMANAGER_UNUSED_MS;

	MQTTMANAGER_INIT_CHECK;

	MQTTMANAGER_MUTEX_LOCK;

	strcpy(val, _connection_ptr(type)->hostname);

	MQTTMANAGER_MUTEX_UNLOCK;
	return MQTTMGR_OK;

}

int MqttManager::get_port(mqtt_type_t type, uint32_t* val, uint32_t ms){

	MQTTMANAGER_UNUSED_MS;

	MQTTMANAGER_INIT_CHECK;

	MQTTMANAGER_MUTEX_LOCK;

	*val = _connection_ptr(type)->port;

	MQTTMANAGER_MUTEX_UNLOCK;
	return MQTTMGR_OK;

}

int MqttManager::get_username(mqtt_type_t type, char* val, uint32_t ms){

	MQTTMANAGER_UNUSED_MS;

	MQTTMANAGER_INIT_CHECK;

	MQTTMANAGER_MUTEX_LOCK;

	strcpy(val, _connection_ptr(type)->username);

	MQTTMANAGER_MUTEX_UNLOCK;
	return MQTTMGR_OK;
}

int MqttManager::get_password(mqtt_type_t type, char* val, uint32_t ms){

	MQTTMANAGER_UNUSED_MS;

	MQTTMANAGER_INIT_CHECK;

	MQTTMANAGER_MUTEX_LOCK;

	strcpy(val, _connection_ptr(type)->password);

	MQTTMANAGER_MUTEX_UNLOCK;
	return MQTTMGR_OK;
}

int MqttManager::get_connection(mqtt_type_t type, struct_mqtt* connection, uint32_t ms){

	MQTTMANAGER_UNUSED_MS;

	MQTTMANAGER_INIT_CHECK;

	MQTTMANAGER_MUTEX_LOCK;

	memcpy(connection, _connection_ptr(type), sizeof(struct_mqtt));

	MQTTMANAGER_MUTEX_UNLOCK;
	return MQTTMGR_OK;

}

int MqttManager::set_hostname(mqtt_type_t type, const char* val, uint32_t ms){

	MQTTMANAGER_UNUSED_MS;

	MQTTMANAGER_INIT_CHECK;

	MQTTMANAGER_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(strcmp(val, _connection_ptr(type)->hostname)!=0){
		// save it
		strcpy(_connection_ptr(type)->hostname, val);
		rc = _save_connection(type);
		if(rc){
			MQTTMANAGER_MUTEX_UNLOCK;
			return MQTTMGR_ERROR_MEMORY;
		}
	}

	MQTTMANAGER_MUTEX_UNLOCK;
	return MQTTMGR_OK;
}

int MqttManager::set_port(mqtt_type_t type, const uint32_t val, uint32_t ms){

	MQTTMANAGER_UNUSED_MS;

	MQTTMANAGER_INIT_CHECK;

	MQTTMANAGER_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(val!=_connection_ptr(type)->port){
		// save it
		_connection_ptr(type)->port = val;
		rc = _save_connection(type);
		if(rc){
			MQTTMANAGER_MUTEX_UNLOCK;
			return MQTTMGR_ERROR_MEMORY;
		}
	}

	MQTTMANAGER_MUTEX_UNLOCK;
	return MQTTMGR_OK;

}

int MqttManager::set_username(mqtt_type_t type, const char* val, uint32_t ms){

	MQTTMANAGER_UNUSED_MS;

	MQTTMANAGER_INIT_CHECK;

	MQTTMANAGER_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(strcmp(val, _connection_ptr(type)->username)!=0){
		// save it
		strcpy(_connection_ptr(type)->username, val);
		rc = _save_connection(type);
		if(rc){
			MQTTMANAGER_MUTEX_UNLOCK;
			return MQTTMGR_ERROR_MEMORY;
		}
	}

	MQTTMANAGER_MUTEX_UNLOCK;
	return MQTTMGR_OK;

}

int MqttManager::set_password(mqtt_type_t type, const char* val, uint32_t ms){

	MQTTMANAGER_UNUSED_MS;

	MQTTMANAGER_INIT_CHECK;

	MQTTMANAGER_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(strcmp(val, _connection_ptr(type)->password)!=0){
		// save it
		strcpy(_connection_ptr(type)->password, val);
		rc = _save_connection(type);
		if(rc){
			MQTTMANAGER_MUTEX_UNLOCK;
			return MQTTMGR_ERROR_MEMORY;
		}
	}

	MQTTMANAGER_MUTEX_UNLOCK;
	return MQTTMGR_OK;
}

int MqttManager::set_connection(mqtt_type_t type, struct_mqtt* connection, uint32_t ms){

	MQTTMANAGER_UNUSED_MS;

	MQTTMANAGER_INIT_CHECK;

	MQTTMANAGER_MUTEX_LOCK;

	int rc = 0;

	// parameter has changed
	if(struct_compare(_connection_ptr(type), connection, sizeof(struct_mqtt))!=0){
		// save it
		memcpy(_connection_ptr(type), connection, sizeof(struct_mqtt));
		rc = _save_connection(type);
		if(rc){
			MQTTMANAGER_MUTEX_UNLOCK;
			return MQTTMGR_ERROR_MEMORY;
		}
	}

	MQTTMANAGER_MUTEX_UNLOCK;
	return MQTTMGR_OK;
}

int MqttManager::set_defaults(bool forced){

	int rc		= 0;
	int ret		= 0;

	rc = _fix_connection(MQTT_NORMAL, forced);
	if(rc>0){
		ret +=rc;
		MQTTMANAGER_WARNING("mqttmgr: normal connection set to default\n");
	} else if (rc<0){
		MQTTMANAGER_ERROR("mqttmgr: normal connection set to default error\n");
		return -1;
	}

	rc = _fix_connection(MQTT_BACKUP, forced);
	if(rc>0){
		ret +=rc;
		MQTTMANAGER_WARNING("mqttmgr: backup connection set to default\n");
	} else if (rc<0){
		MQTTMANAGER_ERROR("mqttmgr: backup connection set to default error\n");
		return -1;
	}

	return ret;
}

int MqttManager::_fix_connection(mqtt_type_t type, bool forced){

	int	 rc		= 0;
	bool erase	= 0;
	bool correct = 0;

	// check if field should be set to default
	if(!forced){

		if(struct_is_empty(_connection_ptr(type), sizeof(struct_mqtt))){
			erase = 1;
		} else {

			// NOW CHECK AND EVENTUALLY CORRECT VALUES

		}
	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_mqtt(_connection_ptr(type));
		}

		rc = _save_connection(type);
		if(rc){
			return -1;
		}

		return 1;
	}

	return 0;

}

struct_mqtt* MqttManager::_connection_ptr(mqtt_type_t type){

	switch(type){
	case MQTT_NORMAL:
		return &_connection_normal;
	case MQTT_BACKUP:
		return &_connection_backup;
	}

	return NULL;

}

int MqttManager::_save_connection(mqtt_type_t type){

	int rc = 0;

	switch(type){
	case MQTT_NORMAL:
		rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_NORMAL, &_connection_normal, sizeof(struct_mqtt));
		MQTTMANAGER_DEBUG("mqttmgr: _save_connection: normal connection has been saved\n");
		break;
	case MQTT_BACKUP:
		rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_MQTT_BACKUP, &_connection_backup, sizeof(struct_mqtt));
		MQTTMANAGER_DEBUG("mqttmgr: _save_connection: backup connection has been saved\n");
		break;
	}

	return rc;

}
