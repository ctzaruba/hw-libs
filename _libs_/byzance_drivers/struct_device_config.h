#ifndef STRUCT_DEVICE_CONFIG_H
#define STRUCT_DEVICE_CONFIG_H
 
#include "mbed.h"

struct struct_device_config {  
  uint32_t  flashflag;          
  uint32_t  bootloader_report;
  uint32_t  configured;
  uint32_t  launched;
  char      alias[64];  
};

#endif /* STRUCT_DEVICE_CONFIG_H */ 
