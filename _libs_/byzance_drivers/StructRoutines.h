#ifndef STRUCT_ROUTINES_H
#define STRUCT_ROUTINES_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
#include "struct_defaults.h"
#include "struct_binary.h"
#include "struct_mqtt.h"
#include "struct_config_ioda.h"
#include "struct_config_device.h"
#include "struct_wifi_credentials.h"
#include "struct_wifi_module.h"
*/

#include "byzance_debug.h"
#include "ByzanceLogger.h"

bool 		struct_is_empty(void *data, uint32_t size);
void 		struct_clean(void *data, uint32_t size);

#endif /* STRUCT_ROUTINES_H */
