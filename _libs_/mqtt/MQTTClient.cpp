#include "MQTTClient.h"

MQTT::Client::Client(MQTTSocket& network, unsigned int command_timeout_ms)  : ipstack(network), packetid()
{
	PAHO_TRACE("paho: zacatek client konstruktoru\n");

    ping_outstanding = false;
    for (int i = 0; i < MAX_MESSAGE_HANDLERS; ++i)
        messageHandlers[i].topicFilter = 0;
    this->command_timeout_ms = command_timeout_ms;
    isconnected = false;

#if MQTTCLIENT_QOS1 || MQTTCLIENT_QOS2
    inflightMsgid = 0;
    inflightQoS = QOS0;
#endif

    PAHO_TRACE("paho: konec client konstruktoru\n");


#if MQTTCLIENT_QOS2
    pubrel = false;
    for (int i = 0; i < MAX_INCOMING_QOS2_MESSAGES; ++i)
        incomingQoS2messages[i] = 0;
#endif
}

#if MQTTCLIENT_QOS2
bool MQTT::Client::isQoS2msgidFree(unsigned short id)
{
    for (int i = 0; i < MAX_INCOMING_QOS2_MESSAGES; ++i)
    {
        if (incomingQoS2messages[i] == id)
            return false;
    }
    return true;
}

bool MQTT::Client::useQoS2msgid(unsigned short id)
{
    for (int i = 0; i < MAX_INCOMING_QOS2_MESSAGES; ++i)
    {
        if (incomingQoS2messages[i] == 0)
        {
            incomingQoS2messages[i] = id;
            return true;
        }
    }
    return false;
}

void MQTT::Client::freeQoS2msgid(unsigned short id)
{
    for (int i = 0; i < MAX_INCOMING_QOS2_MESSAGES; ++i)
    {
        if (incomingQoS2messages[i] == id)
        {
            incomingQoS2messages[i] = 0;
            return;
        }
    }
}
#endif

int MQTT::Client::sendPacket(int length, Countdown& countdown)
{
	PAHO_TRACE("paho: zacatek sendPacket\n");

	BYZANCE_UNUSED_ARG(countdown);
    int rc = FAILURE,
        sent = 0;
        
    while ((sent < length) && (!countdown.expired()))
    {
        rc = ipstack.write(&sendbuf[sent], length - sent, countdown.left_ms());
        if (rc < 0)  // there was an error writing the data
            break;
        sent += rc;
    }
    if (sent == length)
    {
        if (this->keepAliveInterval > 0)
            last_sent.countdown(this->keepAliveInterval); // record the fact that we have successfully sent the packet
        rc = SUCCESS;
    }
    else
        rc = FAILURE;
        
#if PAHO_DEBUGGING_LEVEL!=DEBUG_LEVEL_NONE
    char printbuf[150];
    PAHO_DEBUG("paho: Rc %d from sending packet %s\n", rc, MQTTFormat_toServerString(printbuf, sizeof(printbuf), sendbuf, length));
#endif

    PAHO_TRACE("paho: konec sendPacket, rc = %d\n", rc);

    return rc;
}

int MQTT::Client::decodePacket(int* value, int timeout)
{

	PAHO_TRACE("paho: zacatek decodePacket\n");

    unsigned char c;
    int multiplier = 1;
    int len = 0;
    const int MAX_NO_OF_REMAINING_LENGTH_BYTES = 4;

    *value = 0;
    do
    {
        int rc = MQTTPACKET_READ_ERROR;

        if (++len > MAX_NO_OF_REMAINING_LENGTH_BYTES)
        {
            rc = MQTTPACKET_READ_ERROR; /* bad data */
            goto exit;
        }
        rc = ipstack.read(&c, 1, timeout);
        if (rc != 1)
            goto exit;
        *value += (c & 127) * multiplier;
        multiplier *= 128;
    } while ((c & 128) != 0);
exit:

	PAHO_TRACE("paho: konec decodePacket, vraci se %d\n", len);

    return len;
}


/**
 * If any read fails in this method, then we should disconnect from the network, as on reconnect
 * the packets can be retried.
 * @param timeout the max time to wait for the packet read to complete, in milliseconds
 * @return the MQTT packet type, or -1 if none
 */
int MQTT::Client::readPacket(Countdown& countdown)
{
	int read = 0;

	PAHO_TRACE("paho: zacatek readPacket, timeout = %d\n", countdown.left_ms());

    int rc = FAILURE;
    MQTTHeader header = {0};
    int len = 0;
    int rem_len = 0;
	//int read = 0;

    //TODO: promyslet, jestli timer.left_ms nedat natvrdo na 1500,
    // stejne jako je to u sendPacket

    /* 1. read the header byte.  This has the packet type in it */

    // Third parameter is wait time. Its not necessary to wait here if there is no new packet to read.
    if (ipstack.read(readbuf, 1, 0) != 1)
        goto exit;

    len = 1;
    /* 2. read the remaining length.  This is variable in itself */
    decodePacket(&rem_len, countdown.left_ms());
    len += MQTTPacket_encode(readbuf + 1, rem_len); /* put the original remaining length into the buffer */

    PAHO_TRACE("paho: readPacket: MAX_MQTT_PACKET_SIZE = %d, rem_len = %d, len = %d\n", MAX_MQTT_PACKET_SIZE, rem_len, len);

    /*
     * Reamaining packet size to read is bigger than MAX_MQTT_PACKET_SIZE -> exit
     */
	if (rem_len > (MAX_MQTT_PACKET_SIZE - len))
	{
		PAHO_ERROR("paho: readPacket: buffer overflow\n");
		rc = BUFFER_OVERFLOW;
		goto exit;
	}

	// dokud je něco třeba ještě číst, tak to snažím číst;
	// když vyprší timeout na čtení, vyskočím na konec s chybou
	while(rem_len){
		read = ipstack.read(readbuf + len, rem_len, countdown.left_ms());
		PAHO_TRACE("paho: readPacket pred: timeout = %d, rem_len = %d, read = %d, len = %d\n", countdown.left_ms(), rem_len, read, len);
		if(read>0){
			len+=read;
			rem_len-=read;
		}
		PAHO_TRACE("paho: readPacket po: timeout = %d, rem_len = %d, read = %d, len = %d\n", countdown.left_ms(), rem_len, read, len);

		if((countdown.left_ms())<=0){
			PAHO_ERROR("paho: readPacket: vyprsel timeout pro cteni, t=%d\n", countdown.left_ms());
			goto exit;
		}
	}

	PAHO_TRACE("paho: readPacket: all data are read, t=%d\n", countdown.left_ms());

    header.byte = readbuf[0];
    rc = header.bits.type;
    if (this->keepAliveInterval > 0)
        last_received.countdown(this->keepAliveInterval); // record the fact that we have successfully received a packet
exit:
        
#if PAHO_DEBUGGING_LEVEL!=DEBUG_LEVEL_NONE
	if (rc >= 0)
	{
		char printbuf[50];
		PAHO_TRACE("MQTTClient: Rc %d from receiving packet %s\n", rc, MQTTFormat_toClientString(printbuf, sizeof(printbuf), readbuf, len));
	}
#endif
	PAHO_TRACE("paho: konec readPacket, rc=%d\n", rc);

    return rc;
}


// assume topic filter and name is in correct format
// # can only be at end
// + and # can only be next to separator
bool MQTT::Client::isTopicMatched(char* topicFilter, MQTTString& topicName)
{

	PAHO_TRACE("paho: zacatek isTopicMatched\n");

    char* curf = topicFilter;
    char* curn = topicName.lenstring.data;
    char* curn_end = curn + topicName.lenstring.len;

    while (*curf && curn < curn_end)
    {
        if (*curn == '/' && *curf != '/')
            break;
        if (*curf != '+' && *curf != '#' && *curf != *curn)
            break;
        if (*curf == '+')
        {   // skip until we meet the next separator, or end of string
            char* nextpos = curn + 1;
            while (nextpos < curn_end && *nextpos != '/')
                nextpos = ++curn + 1;
        }
        else if (*curf == '#')
            curn = curn_end - 1;    // skip until end of string
        curf++;
        curn++;
    };

    PAHO_TRACE("paho: konec isTopicMatched\n");

    return (curn == curn_end) && (*curf == '\0');
}

int MQTT::Client::deliverMessage(MQTTString& topicName, Message& message)
{
	PAHO_TRACE("paho: zacatek deliverMessge\n");

    int rc = FAILURE;

    // we have to find the right message handler - indexed by topic
    for (int i = 0; i < MAX_MESSAGE_HANDLERS; ++i)
    {
        if (messageHandlers[i].topicFilter != 0 && (MQTTPacket_equals(&topicName, (char*)messageHandlers[i].topicFilter) ||
                isTopicMatched((char*)messageHandlers[i].topicFilter, topicName)))
        {
            if (messageHandlers[i].fp.attached())
            {
                MessageData md(topicName, message);
                messageHandlers[i].fp(md);
                rc = SUCCESS;
            }
        }
    }

    if (rc == FAILURE && defaultMessageHandler.attached())
    {
        MessageData md(topicName, message);
        defaultMessageHandler(md);
        rc = SUCCESS;
    }

    PAHO_TRACE("paho: konec deliverMessage\n");

    return rc;
}

int MQTT::Client::yield(unsigned long timeout_ms)
{

	//PAHO_DEBUG("paho: skocili jsme do yield\n");
    int rc = FAILURE;
    Countdown countdown;

    //ByzanceLogger::debug("Spoustime countdown\n");
    countdown.countdown_ms(timeout_ms);

	rc = keepalive();
	if(rc){
		isconnected = false;
		PAHO_DEBUG("paho: ODPOJIL SE KLIENT\n");
		return -2;
	}

	if (cycle(countdown) < 0)
	{
		//PAHO_DEBUG("paho: vracime failure\n");
		return SUCCESS;
	}

	//Thread::wait(1);

    return rc;
}

int MQTT::Client::cycle(Countdown& countdown)
{
    /* get one piece of work off the wire and one pass through */

    // read the socket, see what work is due
    int packet_type = readPacket(countdown);

    int len = 0,
        rc = SUCCESS;

    switch (packet_type)
    {
		case FAILURE:
		case BUFFER_OVERFLOW:
			rc = packet_type;
			break;
        case CONNACK:
        case PUBACK:
        case SUBACK:
            break;
        case PUBLISH:
		{
            MQTTString topicName = MQTTString_initializer;
            Message msg;
            if (MQTTDeserialize_publish((unsigned char*)&msg.dup, (int*)&msg.qos, (unsigned char*)&msg.retained, (unsigned short*)&msg.id, &topicName,
                                 (unsigned char**)&msg.payload, (int*)&msg.payloadlen, readbuf, MAX_MQTT_PACKET_SIZE) != 1)
                goto exit;
#if MQTTCLIENT_QOS2
            if (msg.qos != QOS2)
#endif
                deliverMessage(topicName, msg);
#if MQTTCLIENT_QOS2
            else if (isQoS2msgidFree(msg.id))
            {
                if (useQoS2msgid(msg.id))
                    deliverMessage(topicName, msg);
                else
                    WARN("Maximum number of incoming QoS2 messages exceeded");
            }
#endif
#if MQTTCLIENT_QOS1 || MQTTCLIENT_QOS2
            if (msg.qos != QOS0)
            {
                if (msg.qos == QOS1)
                    len = MQTTSerialize_ack(sendbuf, MAX_MQTT_PACKET_SIZE, PUBACK, 0, msg.id);
                else if (msg.qos == QOS2)
                    len = MQTTSerialize_ack(sendbuf, MAX_MQTT_PACKET_SIZE, PUBREC, 0, msg.id);
                if (len <= 0)
                    rc = FAILURE;
                else
                    rc = sendPacket(len, countdown);
                if (rc == FAILURE)
                    goto exit; // there was a problem
            }
            break;
#endif
		}
#if MQTTCLIENT_QOS2
        case PUBREC:
		case PUBREL:
            unsigned short mypacketid;
            unsigned char dup, type;
            if (MQTTDeserialize_ack(&type, &dup, &mypacketid, readbuf, MAX_MQTT_PACKET_SIZE) != 1)
                rc = FAILURE;
            else if ((len = MQTTSerialize_ack(sendbuf, MAX_MQTT_PACKET_SIZE, 
						(packet_type == PUBREC) ? PUBREL : PUBCOMP, 0, mypacketid)) <= 0)
                rc = FAILURE;
            else if ((rc = sendPacket(len, countdown)) != SUCCESS) // send the PUBREL packet
                rc = FAILURE; // there was a problem
            if (rc == FAILURE)
                goto exit; // there was a problem
			if (packet_type == PUBREL)
				freeQoS2msgid(mypacketid);
            break;
			
        case PUBCOMP:
            break;
#endif
        case PINGRESP:
        	//ByzanceLogger::debug(">>>>>>>> Pin outstanding se VYPL\n");
            ping_outstanding = false;
            break;
    }



exit:
    if (rc == SUCCESS)
        rc = packet_type;
    return rc;
}

int MQTT::Client::keepalive()
{
    int rc = SUCCESS;

    if (keepAliveInterval == 0)
    {
        return SUCCESS;
    }

    if(last_sent.expired() && ping_outstanding){	//chci poslat ping, ale jeste neprisla odpoved na predchozi
    	PAHO_ERROR("paho: ping resp wasnt recieved in time\n");
    	return FAILURE;
    }

   //pokud vyprsel aleson jeden z timeoutu a neceka se na odpoved od pingu
    if ((last_sent.expired() || last_received.expired()) && !ping_outstanding){
    	PAHO_DEBUG("paho: trying to send ping\n");

        Countdown countdown(1000);
        int len = MQTTSerialize_pingreq(sendbuf, MAX_MQTT_PACKET_SIZE);

        // ping packet se podarilo serializovat a odeslat
        if (len > 0 && (rc = sendPacket(len, countdown)) == SUCCESS)
        {
        	PAHO_TRACE("paho: >>>> POSLAL JSEM PING, setting ping outstanding\n");
            ping_outstanding = true;
            return SUCCESS;

        // ping packet se nepodarilo serializovat, nebo odeslat
        } else {
        	PAHO_ERROR("paho: >>>> PING PROBLEM -> bude se odpojovat\n");

        	return FAILURE;
        }
    }
    // dlouho se nic neodeslalo A ZAROVEN!!! neprijalo, bude potreba ping
    // odeslani pingrequestu vyresetuje last_sent.expired
    // takze se odpoved na predchozi ping kontroluje az ve chvili, kdy je treba poslat novy ping
/*    if (last_sent.expired() || last_received.expired())
    {

    	PAHO_DEBUG("paho: keepalive: >>>> expirovalo\n");

    	// toto nastane, pokud naposledy server odpovedel na posledni ping
        if (!ping_outstanding)
        {
        	PAHO_DEBUG("paho: keepalive: ping not outstanding\n");

            Countdown countdown(1000);
            int len = MQTTSerialize_pingreq(sendbuf, MAX_MQTT_PACKET_SIZE);

            // ping packet se podarilo serializovat a odeslat
            if (len > 0 && (rc = sendPacket(len, countdown)) == SUCCESS)
            {
            	PAHO_TRACE("paho: >>>> POSLAL JSEM PING\n");
                ping_outstanding = true;
                return SUCCESS;

            // ping packet se nepodarilo serializovat, nebo odeslat
            } else {
            	PAHO_ERROR("paho: >>>> PING PROBLEM -> bude se odpojovat\n");

            	return FAILURE;
            }

        // toto nastane, pokud jsem neodpovedel na ping
        } else {

        	PAHO_TRACE("PING OUTSTANDING = 0\n");

        	return FAILURE;
        }

    // neco bylo pred chvili poslano nebo prijato, ping neni treba
	} else {
		//PAHO_TRACE("paho: keepalive: neni treba\n");
    	return SUCCESS;
    }
*/
    return rc;
}


// only used in single-threaded mode where one command at a time is in process
int MQTT::Client::waitfor(int packet_type, Countdown& countdown)
{
    int rc = FAILURE;

    do
    {
        if (countdown.expired())
            break; // we timed out
    }
    while ((rc = cycle(countdown)) != packet_type);

    return rc;
}

int MQTT::Client::connect(MQTTPacket_connectData& options)
{

	PAHO_TRACE("paho: connect: zacatek funkce\n");

    Countdown countdown(command_timeout_ms);
    int rc = FAILURE;
    int len = 0;

    if (isconnected) // don't send connect packet again if we are already connected
        goto exit;

    this->keepAliveInterval = options.keepAliveInterval;
    this->cleansession = options.cleansession;
    if ((len = MQTTSerialize_connect(sendbuf, MAX_MQTT_PACKET_SIZE, &options)) <= 0)
        goto exit;
    if ((rc = sendPacket(len, countdown)) != SUCCESS)  // send the connect packet
        goto exit; // there was a problem

    PAHO_TRACE("paho: connect: sendPacket prosel")

    if (this->keepAliveInterval > 0)
        last_received.countdown(this->keepAliveInterval);
    // this will be a blocking call, wait for the connack
    if (waitfor(CONNACK, countdown) == CONNACK)
    {
    	PAHO_TRACE("paho: connect: cekam na connack\n");
        unsigned char connack_rc = 255;
        bool sessionPresent = false;
        if (MQTTDeserialize_connack((unsigned char*)&sessionPresent, &connack_rc, readbuf, MAX_MQTT_PACKET_SIZE) == 1)
            rc = connack_rc;
        else
            rc = FAILURE;
    }
    else
    {	rc = FAILURE;
    	PAHO_TRACE("paho: connect: connack neprisel\n");
    }

#if MQTTCLIENT_QOS2
    // resend an inflight publish
    if (inflightMsgid >0 && inflightQoS == QOS2 && pubrel)
    {
        if ((len = MQTTSerialize_ack(sendbuf, MAX_MQTT_PACKET_SIZE, PUBREL, 0, inflightMsgid)) <= 0)
            rc = FAILURE;
        else
            rc = publish(len, countdown, inflightQoS);
    }
    else
#endif
#if MQTTCLIENT_QOS1 || MQTTCLIENT_QOS2
    if (inflightMsgid > 0)
    {
        memcpy(sendbuf, pubbuf, MAX_MQTT_PACKET_SIZE);
        rc = publish(inflightLen, countdown, inflightQoS);
    }
#endif

exit:
	PAHO_TRACE("paho: connect: konec funkce (rc = %d)\n", rc);

    if (rc == SUCCESS)
        isconnected = true;
    return rc;
}

int MQTT::Client::connect()
{
    MQTTPacket_connectData default_options = MQTTPacket_connectData_initializer;
    return connect(default_options);
}

int MQTT::Client::subscribe(const char* topicFilter, enum QoS qos, messageHandler messageHandler)
{

	PAHO_TRACE("paho: subscribe: zacatek subscribe\n");

    int rc = FAILURE;
    Countdown countdown(command_timeout_ms);
    int len = 0;
    MQTTString topic = {(char*)topicFilter, 0, 0};

    if (!isconnected)
        goto exit;

    len = MQTTSerialize_subscribe(sendbuf, MAX_MQTT_PACKET_SIZE, 0, packetid.getNext(), 1, &topic, (int*)&qos);
    if (len <= 0)
        goto exit;
    if ((rc = sendPacket(len, countdown)) != SUCCESS) // send the subscribe packet
        goto exit;             // there was a problem

    PAHO_TRACE("esp: subscribe: sendPacket vratil %d\n", rc);

    if (waitfor(SUBACK, countdown) == SUBACK)      // wait for suback
    {
        int count = 0, grantedQoS = -1;
        unsigned short mypacketid;
        if (MQTTDeserialize_suback(&mypacketid, 1, &count, &grantedQoS, readbuf, MAX_MQTT_PACKET_SIZE) == 1)
            rc = grantedQoS; // 0, 1, 2 or 0x80
        if (rc != 0x80)
        {
            for (int i = 0; i < MAX_MESSAGE_HANDLERS; ++i)
            {
                if (messageHandlers[i].topicFilter == 0)
                {
                    messageHandlers[i].topicFilter = topicFilter;
                    messageHandlers[i].fp.attach(messageHandler);
                    rc = 0;
                    break;
                }
            }
        }
    }
    else
        rc = FAILURE;

exit:

	PAHO_TRACE("paho: subscribe: konec subscribe, rc = %d\n", rc);

    if (rc != SUCCESS)
        isconnected = false;
    return rc;
}

int MQTT::Client::unsubscribe(const char* topicFilter)
{

	PAHO_TRACE("paho: unsubscribe: zacatek unsubscribe\n");

    int rc = FAILURE;
    Countdown countdown(command_timeout_ms);
    MQTTString topic = {(char*)topicFilter, 0, 0};
    int len = 0;

    if (!isconnected)
        goto exit;

    if ((len = MQTTSerialize_unsubscribe(sendbuf, MAX_MQTT_PACKET_SIZE, 0, packetid.getNext(), 1, &topic)) <= 0)
        goto exit;
    if ((rc = sendPacket(len, countdown)) != SUCCESS) // send the unsubscribe packet
        goto exit; // there was a problem

    if (waitfor(UNSUBACK, countdown) == UNSUBACK)
    {
        unsigned short mypacketid;  // should be the same as the packetid above
        if (MQTTDeserialize_unsuback(&mypacketid, readbuf, MAX_MQTT_PACKET_SIZE) == 1)
            rc = 0;
    }
    else
        rc = FAILURE;

exit:
	PAHO_TRACE("paho: unsubscribe: konec unsubscribe, rc = %d", rc);

    if (rc != SUCCESS)
        isconnected = false;
    return rc;
}

int MQTT::Client::publish(int len, Countdown& countdown, enum QoS qos)
{

	PAHO_TRACE("paho: publish: zacatek publish 1");

    int rc;

    if ((rc = sendPacket(len, countdown)) != SUCCESS) // send the publish packet
        goto exit; // there was a problem

#if MQTTCLIENT_QOS1
    if (qos == QOS1)
    {
        if (waitfor(PUBACK, countdown) == PUBACK)
        {
            unsigned short mypacketid;
            unsigned char dup, type;
            if (MQTTDeserialize_ack(&type, &dup, &mypacketid, readbuf, MAX_MQTT_PACKET_SIZE) != 1)
                rc = FAILURE;
            else if (inflightMsgid == mypacketid)
                inflightMsgid = 0;
        }
        else
            rc = FAILURE;
    }
#elif MQTTCLIENT_QOS2
    else if (qos == QOS2)
    {
        if (waitfor(PUBCOMP, countdown) == PUBCOMP)
        {
            unsigned short mypacketid;
            unsigned char dup, type;
            if (MQTTDeserialize_ack(&type, &dup, &mypacketid, readbuf, MAX_MQTT_PACKET_SIZE) != 1)
                rc = FAILURE;
            else if (inflightMsgid == mypacketid)
                inflightMsgid = 0;
        }
        else
            rc = FAILURE;
    }
#endif

exit:

	PAHO_TRACE("paho: publish 1: konec publish, rc = %d\n", rc);

    if (rc != SUCCESS)
        isconnected = false;
    return rc;
}

int MQTT::Client::publish(const char* topicName, void* payload, size_t payloadlen, unsigned short& id, enum QoS qos, bool retained)
{
	PAHO_TRACE("paho: publish 2: zacatek publish2");

    int rc = FAILURE;
    Countdown countdown(command_timeout_ms);
    MQTTString topicString = MQTTString_initializer;
    int len = 0;

    if (!isconnected)
        goto exit;

    topicString.cstring = (char*)topicName;

#if MQTTCLIENT_QOS1 || MQTTCLIENT_QOS2
    if (qos == QOS1 || qos == QOS2)
        id = packetid.getNext();
#endif

    len = MQTTSerialize_publish(sendbuf, MAX_MQTT_PACKET_SIZE, 0, qos, retained, id,
              topicString, (unsigned char*)payload, payloadlen);
    if (len <= 0)
        goto exit;

#if MQTTCLIENT_QOS1 || MQTTCLIENT_QOS2
    if (!cleansession)
    {
        memcpy(pubbuf, sendbuf, len);
        inflightMsgid = id;
        inflightLen = len;
        inflightQoS = qos;
#if MQTTCLIENT_QOS2
        pubrel = false;
#endif
    }
#endif

    rc = publish(len, countdown, qos);
exit:

	PAHO_TRACE("paho: publish 2: konec publish, rc = %d\n", rc);

    return rc;
}

int MQTT::Client::publish(const char* topicName, void* payload, size_t payloadlen, enum QoS qos, bool retained)
{

	PAHO_TRACE("paho: publish 3: zacatek publish");

    unsigned short id = 0;  // dummy - not used for anything
    return publish(topicName, payload, payloadlen, id, qos, retained);
}

int MQTT::Client::publish(const char* topicName, Message& message)
{
	PAHO_TRACE("paho: publish 4: zacatek subscribe");
    return publish(topicName, message.payload, message.payloadlen, message.qos, message.retained);
}

/*
int MQTT::Client::disconnect()
{
    int rc = FAILURE;
    Countdown countdown(command_timeout_ms);     // we might wait for incomplete incoming publishes to complete
    int len = MQTTSerialize_disconnect(sendbuf, MAX_MQTT_PACKET_SIZE);
    if (len > 0)
        rc = sendPacket(len, countdown.left_ms());            // send the disconnect packet

    isconnected = false;
    return rc;
}
*/