
#if !defined(MQTTETHERNET_H)
#define MQTTETHERNET_H

#include "MQTTmbed.h"
#include "EthernetInterface.h"
#include "MQTTSocket.h"

class MQTTEthernet : public MQTTSocket
{
public:    

	// todo: to tu nebylo
	bool connected = 0;

    MQTTEthernet()
    {
    	connected = 0;
        eth.init();                          // Use DHCP
    }
    
    char Connect(unsigned int timeout_ms=15000){
    	connected = 1;
    	return eth.connect(timeout_ms);
    }

    EthernetInterface& getEth()
    {
        return eth;
    }
    
    void reconnect()
    {
        eth.connect();  // nothing I've tried actually works to reconnect 
    }
    
private:

    EthernetInterface eth;
    
};


#endif
