#if !defined(MQTTWIFISOCKET_H)
#define MQTTWIFISOCKET_H

//#include "MQTTmbed.h"

#include "ESP8266.h"

class MQTTWifiSocket
{
public:    

	bool connected = 0;

	/*
	konstruktor
	*/
	MQTTWifiSocket(ESP8266 *wifi) {
		ByzanceLogger::debug("wifisocket: konstruktor\n");
		_wifi = wifi;
	}

	/*
	destruktor
	*/
	~MQTTWifiSocket() {
		ByzanceLogger::debug("wifisocket: destruktor\n");
	}

	/*
	parametry?
	*/
	int connect(char* hostname, int port, int timeout=1000)
	{
		ByzanceLogger::debug("wifisocket: connect host=%s, port=%d, timeout=%d\n", hostname, port, timeout);
		connected = 1;
		int rc = 0;
		return rc;
	}

	/*
	parametry?
	*/
	//  Number of received bytes on success, negative error code on failure
	int read(unsigned char* buffer, int len, int timeout)
	{
		//ByzanceLogger::debug("wifisocket: read %d, timeout = %d\n", len, timeout);

		int rc;

		rc = _wifi->read(SOCKET_MQTT, (char*)buffer, len);

		return rc;
	}

	/*
	parametry?
	*/
	// Number of sent bytes on success, negative error code on failure
	int write(unsigned char* buffer, int len, int timeout)
	{
		//ByzanceLogger::debug("wifisocket: write len=%d, timeout = %d\n", len, timeout);

		_wifi->write(SOCKET_MQTT, (char*)buffer, len);

		return len;
	}

	/*
	parametry?
	*/
	bool isConnected()
	{
		//ByzanceLogger::debug("wifisocket: isconnected\n");
		return connected;
	}

	/*
	parametry?
	*/
	int disconnect()
	{
		ByzanceLogger::debug("wifisocket: disconnect\n");
		connected = 0;
		int rc = 0;
		return rc;
	}
    
private:

	ESP8266 *_wifi;
    
};      

#endif /* MQTTWIFISOCKET_H */ 
