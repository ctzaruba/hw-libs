#ifndef SUPPORT_FUNCTIONS_H
#define SUPPORT_FUNCTIONS_H

#include "mbed.h"
#include <string>
#include <vector>


#define MQTT_MAX_TOPIC_SIZE		128
#define MQTT_MAX_PAYLOAD_SIZE	2048
#define MQTT_MAX_OVERHEAD_SIZE	10
#define MQTT_MAX_PACKET_SIZE 	MQTT_MAX_TOPIC_SIZE + MQTT_MAX_PAYLOAD_SIZE + MQTT_MAX_OVERHEAD_SIZE




/*
 * Used for determining FULL ID
 */
#if defined(TARGET_BYZANCE_YODAG2)
	#define STM32_UUID ((uint32_t *)0x1FFF7A10)		// STM32F4 - RM0090.pdf
#elif defined(TARGET_BYZANCE_BUSKITG2)
	#define STM32_UUID ((uint32_t *)0x1FFFF7AC)		// STM32F0 - RM0091.pdf
#elif defined(TARGET_BYZANCE_WRLSKITG2)
	#define STM32_UUID ((uint32_t *)0x1FFFF7AC)		// STM32F0 - RM0091.pdf
#else
	#error "Unknown target."
#endif

#if defined(TARGET_BYZANCE_YODAG2)
void get_mac_address(char *addr);
#endif

int get_subtopic(string topic, char* subtopic, uint8_t level);
vector<int> find_location(string sample, char c);

void get_full_id(char * pcID);

uint32_t get_chip_seed(void);

#endif /* SUPPORT_FUNCTIONS_h */
