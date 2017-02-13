#ifndef YODA_CONFIG_STRUCT_H
#define YODA_CONFIG_STRUCT_H
 
#include "mbed.h"

struct yoda_config_struct {  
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

#endif /* YODA_CONFIG_STRUCT_H */ 
