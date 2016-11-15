#if !defined(MQTTWIFISOCKET_H)
#define MQTTWIFISOCKET_H

//#include "MQTTmbed.h"

//#include "ESP8266.h"

class MQTTWifiSocket
{
public:    

	bool connected = 0;

	/*
	konstruktor
	*/
	MQTTWifiSocket(int cislo) {

	}

	/*
	destruktor
	*/
	~MQTTWifiSocket() {

	}

	/*
	parametry?
	*/
	int connect(char* hostname, int port, int timeout=1000)
	{
		int rc = 0;
		return rc;
	}

	/*
	parametry?
	*/
	int read(unsigned char* buffer, int len, int timeout)
	{
		int rc = 0;
		return rc;
	}

	/*
	parametry?
	*/
	int write(unsigned char* buffer, int len, int timeout)
	{
		int rc = 0;
		return rc;
	}

	/*
	parametry?
	*/
	bool isConnected()
	{
		return connected;
	}

	/*
	parametry?
	*/
	int disconnect()
	{
		int rc = 0;
		return rc;
	}
    
private:

    
};      

#endif /* MQTTWIFISOCKET_H */ 
