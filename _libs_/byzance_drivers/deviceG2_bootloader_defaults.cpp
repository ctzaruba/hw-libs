#if defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) ||  defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER)

#include "deviceG2_bootloader_defaults.h"

void set_defaults(IntMem *intmem, char* prefix){

	uint32_t rc		= 0;

	struct_binary			bin;
	struct_config_device	conf;

	/*
	 * CLEAR BINARIES INFO
	 */
	// bootloader
	intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BOOTLOADER, &bin, sizeof(struct_binary));
	if(struct_is_empty(&bin, sizeof(struct_binary))){
		pc_printf("%sBINARY bootloader is unknown\n", prefix);
		defaults_struct_bin(&bin);
		rc = intmem->write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BOOTLOADER, &bin, sizeof(struct_binary));
		if(rc){
			pc_printf("%sBINARY bootloader set to default\n", prefix);
		}
	}

	// firmware
	intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_FIRMWARE, &bin, sizeof(struct_binary));
	if(struct_is_empty(&bin, sizeof(struct_binary))){
		pc_printf("%sBINARY firmware is unknown\n", prefix);
		defaults_struct_bin(&bin);
		rc = intmem->write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_FIRMWARE, &bin, sizeof(struct_binary));
		if(rc){
			pc_printf("%sBINARY firmware set to default\n", prefix);
		}
	}

	// backup
	intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP, &bin, sizeof(struct_binary));
	if(struct_is_empty(&bin, sizeof(struct_binary))){
		pc_printf("%sBINARY backup is unknown\n", prefix);
		defaults_struct_bin(&bin);
		rc = intmem->write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_BACKUP, &bin, sizeof(struct_binary));
		if(rc){
			pc_printf("%sBINARY backup set to default\n", prefix);
		}
	}

	/*
	 * CLEAR CONFIGURATION structure
	 */
	intmem->read_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_CONFIGURATION, &conf, sizeof(struct_config_device));
	if(struct_is_empty(&conf, sizeof(struct_config_device))){
		pc_printf("%sCONFIG device is unknown\n", prefix);
		defaults_struct_config_device(&conf);
		rc = intmem->write_data(INTPART_CONFIG, INTMEM_OFFSET_STRUCT_CONFIGURATION, &conf, sizeof(struct_config_device));
		if(rc){
			pc_printf("%sCONFIG device set to default\n", prefix);
		}
	}

}

#endif /* defined(TARGET_BYZANCE_WRLSKITG2_BOOTLOADER) ||  defined(TARGET_BYZANCE_BUSKITG2_BOOTLOADER) */
