#ifndef MQTT_STRUCT_H
#define MQTT_STRUCT_H
 
#include "mbed.h"

struct mqtt_struct {
  
  char		hostname[64];
  uint32_t  port;
  char		username[64];
  char		password[64];
  
};

#endif /* MQTT_STRUCT_H */ 
