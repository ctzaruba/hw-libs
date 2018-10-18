/**
 * File name: sample_request.h
 *
 * @author Borys
 */
#ifndef COSEM_OBJECTS_H_
#define COSEM_OBJECTS_H_

#define CLASS_ID_1        0x00, 0x01
#define CLASS_ID_3        0x00, 0x03
#define CLASS_ID_32768    0x80, 0x00
#define CLASS_ID_32770    0x80, 0x02

#define CLASS_VERSION_0   0x00

#define COSEM_DEVICE_FIRMWARE_VER_1_0_0_2_0_0 {1, 0,  0,  2, 0, 0, CLASS_ID_1, CLASS_VERSION_0}
#define POWER_ON_TIME_1_0_94_49_0_1           {1, 0, 94, 49, 0, 1, CLASS_ID_1, CLASS_VERSION_0}
#define PUBLIC_KEY_1_0_94_49_0_2              {1, 0, 94, 49, 0, 2, CLASS_ID_1, CLASS_VERSION_0}

#endif /* COSEM_OBJECTS_H_ */
