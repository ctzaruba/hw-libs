#ifndef STRUCT_CONFIG_YODA_H
#define STRUCT_CONFIG_YODA_H
 
#include <stdint.h>

struct struct_config_yoda {  
  uint32_t  flashflag;
  uint32_t  autobackup;
  uint32_t  wdenable;
  uint32_t  wdtime;
  uint32_t  blreport;
  uint32_t  netsource;
  uint32_t  configured;
  uint32_t  launched;
  char		alias[64];
  uint32_t	trusted;
  uint32_t	backuptime;
  uint32_t	webview;
  uint32_t	webport;
  uint32_t	timeoffset;
  uint32_t	timesync;
  uint32_t	lowpanbr;
  uint32_t	restartbl;
  uint32_t	autojump;
};

#endif /* STRUCT_CONFIG_YODA_H */ 
