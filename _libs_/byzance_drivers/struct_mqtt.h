#ifndef STRUCT_MQTT_H
#define STRUCT_MQTT_H
 
#include <stdint.h>

struct struct_mqtt {
  
  char		hostname[64];
  uint32_t  port;
  char		username[64];
  char		password[64];
  
};

#endif /* STRUCT_MQTT_H */ 
