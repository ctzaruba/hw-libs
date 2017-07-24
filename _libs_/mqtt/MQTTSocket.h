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
		mysock->close();
		delete mysock;
	}

	void init(NetworkInterface *itf) {
		mysock = new TCPSocket(itf);
	}

	// 0 on success, negative if error
    int connect(char* hostname, int port, int timeout=1000) {

		int rc = -1;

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

    // 0 on success, negative if error
	int connect(const SocketAddress &address, int timeout=1000) {
		int rc = -1;

		//mysock->set_blocking(false);
		mysock->set_blocking(true);
		mysock->set_timeout(timeout);

		// 0 on success, negative error code on failure
		rc = mysock->connect(address);
		if(rc==0){
			connected = 1;
		} else {
			connected = 0;
		}

		return rc;
	}

    int read(unsigned char* buffer, int len, int timeout) {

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
    
    int write(unsigned char* buffer, int len, int timeout) {

			//mysock->set_blocking(false);
			mysock->set_blocking(true);
			mysock->set_timeout(timeout);

			int rc;
			// Number of sent bytes on success, negative error code on failure
			rc = mysock->send((char*)buffer, len);

			//if(rc<0) connected = 0;

			return rc;

    }

    bool is_connected(){
        return connected;
    }
    
    int disconnect(){

		int rc = 0;

		//0 on success, negative error code on failure
		rc = mysock->close();

		if(!rc) connected = 0;

		return rc;
    }
    
    int bind(uint16_t port){
    	return mysock->bind(port);
    }

private:

    // pouze pro ethernet
    TCPSocket *mysock = NULL;
    
    // zdroj, odkud budeme tahat internet (wifi nebo ethernet)
    Netsource_t	_netsource;

};



#endif /* MQTTETHSOCKET_H */
