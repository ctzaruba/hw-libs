#ifndef STRUCT_MQTT_H
#define STRUCT_MQTT_H
 
#include <stdint.h>

#define MQTT_HOSTNAME_MAX_SIZE	128
#define MQTT_USERNAME_MAX_SIZE	48
#define MQTT_PASSWORD_MAX_SIZE	48

struct mqtt_connection {
  char		hostname[MQTT_HOSTNAME_MAX_SIZE];
  uint32_t  port;
};

struct mqtt_credentials{
	char	username[MQTT_USERNAME_MAX_SIZE];
	char	password[MQTT_PASSWORD_MAX_SIZE];
};

#endif /* STRUCT_MQTT_H */ 
