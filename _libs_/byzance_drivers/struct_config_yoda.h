#ifndef STRUCT_CONFIG_YODA_H
#define STRUCT_CONFIG_YODA_H
 
#include <stdint.h>

struct struct_config_yoda {  
  uint32_t  flashflag;
  uint32_t  autobackup;
  uint32_t  not_implemented_0;
  uint32_t  not_implemented_1;
  uint32_t  bootloader_report;
  uint32_t  netsource;
  uint32_t  configured;
  uint32_t  launched;
  char      alias[64];  
};

#endif /* STRUCT_CONFIG_YODA_H */ 
