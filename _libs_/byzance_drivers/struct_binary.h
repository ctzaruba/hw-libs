#ifndef STRUCT_BINARY_H
#define STRUCT_BINARY_H

#include <stdint.h>
//sizeof(struct_binary) ==  16+64+64 = 144

struct struct_binary {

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

#endif /* STRUCT_BINARY_H */ 
