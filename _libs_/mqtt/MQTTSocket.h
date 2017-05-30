/*******************************************************************************
 * Copyright (c) 2014 IBM Corp.
 *
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v1.0
 * and Eclipse Distribution License v1.0 which accompany this distribution.
 *
 * The Eclipse Public License is available at
 *    http://www.eclipse.org/legal/epl-v10.html
 * and the Eclipse Distribution License is available at
 *   http://www.eclipse.org/org/documents/edl-v10.php.
 *
 * Contributors:
 *    Ian Craggs - initial API and implementation and/or initial documentation
 *******************************************************************************/

#if !defined(MQTTETHSOCKET_H)
#define MQTTETHSOCKET_H

#include "TCPSocket.h"
#include "EthernetInterface.h"
#include "ESP8266.h"
#include "byzance_debug.h"
#include "enum_netsource.h"

#ifndef MQTTSOCKET_DEBUGGING_LEVEL
#define MQTTSOCKET_DEBUGGING_LEVEL		DEBUG_LEVEL_NONE
#endif

#if MQTTSOCKET_DEBUGGING
	#if MQTTSOCKET_DEBUGGING_LEVEL >= DEBUG_LEVEL_LOG
		#define MQTTSOCKET_LOG(...);		ByzanceLogger::log(__VA_ARGS__);
	#else
		#define MQTTSOCKET_LOG(...);		{}
	#endif

	#if MQTTSOCKET_DEBUGGING_LEVEL >= DEBUG_LEVEL_ERROR
		#define MQTTSOCKET_ERROR(...);		ByzanceLogger::error(__VA_ARGS__);
	#else
		#define MQTTSOCKET_ERROR(...);		{}
	#endif

	#if MQTTSOCKET_DEBUGGING_LEVEL >= DEBUG_LEVEL_WARNING
		#define MQTTSOCKET_WARNING(...);	ByzanceLogger::warning(__VA_ARGS__);
	#else
		#define MQTTSOCKET_WARNING(...);	{}
	#endif

	#if MQTTSOCKET_DEBUGGING_LEVEL >= DEBUG_LEVEL_INFO
		#define MQTTSOCKET_INFO(...);		ByzanceLogger::info(__VA_ARGS__);
	#else
		#define MQTTSOCKET_INFO(...);	{}
	#endif

	#if MQTTSOCKET_DEBUGGING_LEVEL >= DEBUG_LEVEL_DEBUG
		#define MQTTSOCKET_DEBUG(...);		ByzanceLogger::debug(__VA_ARGS__);
	#else
		#define MQTTSOCKET_DEBUG(...);		{}
	#endif

	#if MQTTSOCKET_DEBUGGING_LEVEL >= DEBUG_LEVEL_TRACE
		#define MQTTSOCKET_TRACE(...);		ByzanceLogger::trace(__VA_ARGS__);
	#else
		#define MQTTSOCKET_TRACE(...);		{}
	#endif

#else
	#define MQTTSOCKET_LOG(...);		{}
	#define MQTTSOCKET_ERROR(...);		{}
	#define MQTTSOCKET_WARNING(...);	{}
	#define MQTTSOCKET_INFO(...);		{}
	#define MQTTSOCKET_DEBUG(...);		{}
	#define MQTTSOCKET_TRACE(...);		{}
#endif

class MQTTSocket
{
public:    

	bool connected = 0;

	MQTTSocket(){
		connected = 0;
	}

	~MQTTSocket(){
		delete mysock;
	}

	void init_eth(EthernetInterface *eth) {
		mysock = new TCPSocket(eth);
	}

#if defined(TARGET_BYZANCE_YODAG2)
	void init_wifi(ESP8266 *wifi) {
		_wifi = wifi;
	}
#endif

	void set_netsource(Netsource_t source){

		_netsource= source;

		switch(_netsource){
			case NETSOURCE_ETHERNET:
				MQTTSOCKET_INFO("MQTTsocket: bude se pouzivat ETHERNET\n");
				break;
			case NETSOURCE_WIFI:
				MQTTSOCKET_INFO("MQTTsocket: bude se pouzivat WIFI\n");
				break;
			default:
				MQTTSOCKET_INFO("MQTTsocket: nezname rozhrani pro Internet\n");
		}
	}

	// 0 on success, negative if error
    int connect(char* hostname, int port, int timeout=1000) {

		int rc = -1;

		if(_netsource == NETSOURCE_ETHERNET){
			//mysock->set_blocking(false);
			mysock->set_blocking(true);
			mysock->set_timeout(timeout);

			// 0 on success, negative error code on failure
			rc = mysock->connect(hostname, port);
			if(rc==0){
				connected = 1;
			} else {
				connected = 0;
			}

			return rc;

		}

#if defined(TARGET_BYZANCE_YODAG2)
		else if (_netsource == NETSOURCE_WIFI){

    		MQTTSOCKET_INFO("MQTTsocket: connect host=%s, port=%d, timeout=%d\n", hostname, port, timeout);
    		rc = _wifi->connect_mqtt(hostname, port, timeout);
    		if(rc==0){
    			connected = 1;
    		} else {
    			connected = 0;
    			MQTTSOCKET_WARNING("MQTTsocket: connect vratil %d\n", rc);
    		}

    		return rc;
    	}
#endif

		return -1;

    }

    int read(unsigned char* buffer, int len, int timeout)
    {
    	if(_netsource == NETSOURCE_ETHERNET){
			//mysock->set_blocking(false);
			mysock->set_blocking(true);
			mysock->set_timeout(timeout);

			int rc;
			//  Number of received bytes on success, negative error code on failure
			rc = mysock->recv((char*)buffer, len);

			MQTTSOCKET_TRACE("MQTTSocket: recv vratil %d\n", rc);

			//if(rc<0) connected = 0;


			return rc;

    	}

#if defined(TARGET_BYZANCE_YODAG2)
    	else if(_netsource == NETSOURCE_WIFI){
    		//MQTTSOCKET_DEBUG("MQTTsocket: read %d, timeout = %d\n", len, timeout);

    		int rc;

    		rc = _wifi->read(SOCKET_MQTT, (char*)buffer, len);

    		MQTTSOCKET_TRACE("MQTTSocket: cteni z ESP vratilo %d\n", rc);

    		if(rc<0) connected = 0;

    		return rc;
    	}
#endif

    	return -1;
    }
    
    int write(unsigned char* buffer, int len, int timeout)
    {
    	if(_netsource == NETSOURCE_ETHERNET){
			//mysock->set_blocking(false);
			mysock->set_blocking(true);
			mysock->set_timeout(timeout);

			int rc;
			// Number of sent bytes on success, negative error code on failure
			rc = mysock->send((char*)buffer, len);

			//if(rc<0) connected = 0;

			return rc;
    	}

#if defined(TARGET_BYZANCE_YODAG2)
    	else if (_netsource == NETSOURCE_WIFI){
    		MQTTSOCKET_TRACE("MQTTsocket: write len=%d, timeout = %d\n", len, timeout);

    		int rc;
    		rc = _wifi->write(SOCKET_MQTT, (char*)buffer, len);

    		MQTTSOCKET_TRACE("MQTTSocket: zapis do ESP vratil %d\n", rc);

    		if(rc<0) connected = 0;

    		return rc;
    	}
#endif

    	return -1;
    }

    bool isConnected()
    {
        return connected;
    }
    
    int disconnect()
    {
    	if(_netsource == NETSOURCE_ETHERNET){
			int rc = 0;

			//0 on success, negative error code on failure
			rc = mysock->close();

			if(!rc) connected = 0;

			return rc;

    	}

#if defined(TARGET_BYZANCE_YODAG2)
    	else if(_netsource == NETSOURCE_WIFI){
    		MQTTSOCKET_TRACE("MQTTsocket: disconnect\n");
    		connected = 0;
    		int rc = 0;
    		return rc;
    	}
#endif

    	return -1;
    }
    
private:

    // pouze pro ethernet
    TCPSocket *mysock = NULL;
    
    // zdroj, odkud budeme tahat internet (wifi nebo ethernet)
    Netsource_t	_netsource = NETSOURCE_UNKNOWN;

#if defined(TARGET_BYZANCE_YODAG2)
    // pointer na wifinu
    ESP8266 *_wifi = NULL;
#endif

};



#endif /* MQTTETHSOCKET_H */
