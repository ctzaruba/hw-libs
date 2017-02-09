#ifndef BINARY_STRUCT_H
#define BINARY_STRUCT_H
 
#include "mbed.h"

//sizeof(binary_struct) ==  16+64+64 = 144

struct binary_struct {

	uint8_t version_name;
	uint8_t	version_major;
	uint8_t version_minor;
	uint8_t version_patch;
  
	uint32_t size;
	uint32_t crc;
	uint32_t timestamp;
  
	char build_id[64];
	char name[64];
  
};

#endif /* BINARY_STRUCT_H */ 
