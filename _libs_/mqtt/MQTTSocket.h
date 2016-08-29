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

#if !defined(MQTTSOCKET_H)
#define MQTTSOCKET_H

#include "MQTTmbed.h"
#include "TCPSocket.h"
#include "EthernetInterface.h"

class MQTTSocket
{
public:    

	bool connected = 0;

	MQTTSocket(EthernetInterface *eth) {
		mysock = new TCPSocket(eth);
	}

    int connect(char* hostname, int port, int timeout=1000)
    {
    	connected = 1; // TODO něco s tím udělat
    	mysock->set_blocking(false);
    	mysock->set_timeout(timeout);

    	int rc;
    	// 0 on success, negative error code on failure
    	rc = mysock->connect(hostname, port);
    	return rc;

    }

    int read(unsigned char* buffer, int len, int timeout)
    {
    	mysock->set_blocking(false);
    	mysock->set_timeout(timeout);

    	int rc;
    	//  Number of received bytes on success, negative error code on failure
        rc = mysock->recv((char*)buffer, len);
        return rc;
    }
    
    int write(unsigned char* buffer, int len, int timeout)
    {
    	mysock->set_blocking(false);
    	mysock->set_timeout(timeout);

    	int rc;
    	// Number of sent bytes on success, negative error code on failure
        rc = mysock->send((char*)buffer, len);
        return rc;
    }



    bool isConnected()
    {
        return connected;
        //TODO: mysock.is_connected();
    }
    
    int disconnect()
    {
    	connected = 0; // TODO něco s tím udělat
        return mysock->close();
    }
    
private:

    TCPSocket *mysock;
    
};



#endif
