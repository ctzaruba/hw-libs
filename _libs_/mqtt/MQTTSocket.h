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

#include "MQTTmbed.h"
#include "TCPSocket.h"
#include "EthernetInterface.h"
#include "Byzance_YODAG2.h"
#include "ESP8266.h"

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

	void init_wifi(ESP8266 *wifi) {
		_wifi = wifi;
	}

	void set_netsource(Netsource_t source){

		_netsource= source;

		switch(_netsource){
			case NETSOURCE_ETHERNET:
				ByzanceLogger::info("MQTTsocket: bude se pouzivat ETHERNET\n");
				break;
			case NETSOURCE_WIFI:
				ByzanceLogger::info("MQTTsocket: bude se pouzivat WIFI\n");
				break;
			default:
				ByzanceLogger::info("MQTTsocket: nezname rozhrani pro Internet\n");
		}
	}

	// 0 on success, negative if error
    int connect(char* hostname, int port, int timeout=1000) {

		int rc;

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

		} else if (_netsource == NETSOURCE_WIFI){

    		ByzanceLogger::debug("MQTTsocket: connect host=%s, port=%d, timeout=%d\n", hostname, port, timeout);
    		rc = _wifi->connect_mqtt(hostname, port, timeout);
    		if(rc==0){
    			connected = 1;
    		} else {
    			connected = 0;
    		}
    		ByzanceLogger::debug("MQTTsocket: connect vratil %d\n", rc);
    		return rc;
    	}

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

			//ByzanceLogger::debug("recv vratil %d\n", rc);

			//if(rc<0) connected = 0;


			return rc;

    	} else if(_netsource == NETSOURCE_WIFI){
    		//ByzanceLogger::debug("MQTTsocket: read %d, timeout = %d\n", len, timeout);

    		int rc;

    		rc = _wifi->read(SOCKET_MQTT, (char*)buffer, len);

    		//ByzanceLogger::debug("MQTTSocket: cteni z ESP vratilo %d\n", rc);

    		return rc;
    	}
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
    	} else if (_netsource == NETSOURCE_WIFI){
    		//ByzanceLogger::debug("MQTTsocket: write len=%d, timeout = %d\n", len, timeout);

    		int rc;
    		rc = _wifi->write(SOCKET_MQTT, (char*)buffer, len);

    		//ByzanceLogger::debug("MQTTSocket: zapis do ESP vratil %d\n", rc);

    		return rc;
    	}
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

    	} else if(_netsource == NETSOURCE_WIFI){
    		ByzanceLogger::debug("MQTTsocket: disconnect\n");
    		connected = 0;
    		int rc = 0;
    		return rc;
    	}
    }
    
private:

    // pouze pro ethernet
    TCPSocket *mysock = NULL;
    
    // zdroj, odkud budeme tahat internet (wifi nebo ethernet)
    Netsource_t	_netsource = NETSOURCE_UNKNOWN;

    // pointer na wifinu
    ESP8266 *_wifi = NULL;

};



#endif /* MQTTETHSOCKET_H */
