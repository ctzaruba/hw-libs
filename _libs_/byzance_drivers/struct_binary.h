#ifndef STRUCT_BINARY_H
#define STRUCT_BINARY_H

#include <stdint.h>
//sizeof(struct_binary) ==  16+64+64 = 144


#define BINARY_BUILD_ID_MAX_LENGTH		((uint8_t) 64)
#define BINARY_NAME_MAX_LENGTH			((uint8_t) 64)

typedef enum : unsigned char {
	BINSTRUCT_STATE_INVALID,	// upload or write in progress
	BINSTRUCT_STATE_VALID,		// binary uploaded or written + verified
	BINSTRUCT_STATE_ERASING,	// erase in progress
	BINSTRUCT_STATE_ERASED,		// sucesfully erased
	_BINSTRUCT_STATE_LAST = BINSTRUCT_STATE_ERASED // support field for automatic detection of last item
} bin_state_t;

struct struct_binary {
	uint8_t version_name;
	uint8_t	version_major;
	uint8_t version_minor;
	uint8_t version_patch;
  
	uint32_t size;
	uint32_t crc;
	uint32_t timestamp;
  
	char build_id[BINARY_BUILD_ID_MAX_LENGTH];
	char name[BINARY_NAME_MAX_LENGTH];
  
	bin_state_t state;
};

#endif /* STRUCT_BINARY_H */ 
