#ifndef STRUCT_CONFIG_YODA_H
#define STRUCT_CONFIG_YODA_H
 
#include <stdint.h>

struct struct_config_yoda {  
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

#endif /* STRUCT_CONFIG_YODA_H */ 
