#ifndef STRUCT_YODA_CONFIG_H
#define STRUCT_YODA_CONFIG_H
 
#include "mbed.h"

struct struct_yoda_config {  
  uint32_t  flashflag;
  uint32_t  autobackup;
  uint32_t  mqtt_debug;
  uint32_t  mqtt_debug_level;
  uint32_t  bootloader_report;
  uint32_t  netsource;
  uint32_t  configured;
  uint32_t  launched;
  char      alias[64];  
};

#endif /* STRUCT_YODA_CONFIG_H */ 
