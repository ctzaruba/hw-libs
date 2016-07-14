#ifndef BYZANCE_H
#define BYZANCE_H

#include "mbed.h"
#include "rtos.h"

#include "ByzanceLogger.h"

#include "ByzanceCore.h"
#include "ByzanceMacros.h"

/*
 * Supported targets:
 * TARGET_BYZANCE_YODAG2
 * TARGET_BYZANCE_YODAG2_BOOTLOADER
 */

#include "Byzance_YODAG2.h"

/*
 * Supported targets:
 * TARGET_BYZANCE_WRLSKITG2
 * TARGET_BYZANCE_WRLSKITG2_BOOTLOADER
 * TARGET_BYZANCE_BUSKITG2
 * TARGET_BYZANCE_BUSKITG2_BOOTLOADER
 */
#include "Byzance_PADAWANG2.h"

#include "build_datetime.h"

#endif
