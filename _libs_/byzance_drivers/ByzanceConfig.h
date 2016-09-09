#ifndef _BYZANCE_SETTINGS_H
#define _BYZANCE_SETTINGS_H

#include "mbed.h"

/*
 * nastavení PAHO knihovny, kolik callbacků dokáže zaregistrovat
 */
#define MQTT_MAX_MESSAGE_HANDLERS	10

/*
 * nastavení MQTT packetu
 */
#define MQTT_MAX_TOPIC_SIZE			128
#define MQTT_MAX_PAYLOAD_SIZE		2048
#define MQTT_MAX_OVERHEAD_SIZE		10
#define MQTT_MAX_PACKET_SIZE		MQTT_MAX_TOPIC_SIZE + MQTT_MAX_PAYLOAD_SIZE + MQTT_MAX_OVERHEAD_SIZE
#define	MQTT_MAX_SINGLE_BUFF		(MQTT_MAX_TOPIC_SIZE > MQTT_MAX_PAYLOAD_SIZE ? MQTT_MAX_TOPIC_SIZE: MQTT_MAX_PAYLOAD_SIZE)

/*
 *	zap/vyp zpráv v komunikačním vláknu
 */
#define ENABLE_COMMUNICATION_THREAD_MESSAGES		1

#endif /* _BYZANCE_SETTINGS_H */
