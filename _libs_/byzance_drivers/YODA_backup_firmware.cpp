#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)

#include "YODA_backup_firmware.h"
                                                               
int backup_firmware_prepare(ExtMem *extmem){

	struct_binary	bin_firmware;
	struct_binary	bin_backup;
	uint32_t		cnt = 0;
	uint32_t 		rc = 0;

	BACKUP_TRACE("backup_firmware_prepare: start\n");

	/*
	 * CLEAN USED STRUCTS
	 */
	struct_clean(&bin_firmware, sizeof(struct_binary));
	struct_clean(&bin_backup, sizeof(struct_binary));

	/*
	 * LOAD AND SHOW FIRMWARE INFO
	 */
	rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_firmware, sizeof(struct_binary));
	if(rc){
		BACKUP_ERROR("backup_firmware_prepare: firmware load unsuccessful\n");
		return -1;
	}

	/*
	 * CHECK AND REPAIR BIN SIZE
	 */
	// MCU program size is not set -> assume to full MCU flash size
	if((bin_firmware.size == 0x00000000)||(bin_firmware.size == 0xFFFFFFFF)){
		bin_firmware.size = INTMEM_SIZEOF_FIRMWARE;
		BACKUP_WARNING("backup_firmware_prepare: unknown firmware size, assumed to %d bytes\n", bin_firmware.size);

		// save firmware bin with corrected size
		rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_firmware, sizeof(struct_binary));
		if(rc){
			BACKUP_ERROR("backup_firmware_prepare: firmware write unsuccessful\n");
			return -1;
		}
	}

	// binary is bigger than real FIRMWARE section
	if(bin_firmware.size>INTMEM_SIZEOF_FIRMWARE) {
		BACKUP_ERROR("backup_firmware_prepare: firmware is too big (%d, max %d)\n", bin_firmware.size, INTMEM_SIZEOF_FIRMWARE);
		return -2;
	}

	/*
	 * FROM NOW FIRMWARE IS VALID, show it
	 */
	BACKUP_TRACE("backup_firmware_prepare: build_id=%s, size=%d\n", bin_firmware.build_id, bin_firmware.size);
	show_binary(&bin_firmware);

	/*
	 * LOAD BACKUP INFO
	 */
	rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_backup, sizeof(struct_binary));
	if(rc){
		BACKUP_ERROR("backup_firmware_prepare: backup load unsuccessful\n");
		return -1;
	}

	/*
	 * FIRMWARE IS BACKED UP AND BACKUP IS VALID?
	 */
	if((bin_backup.build_id == bin_firmware.build_id) && (bin_backup.state==BINSTRUCT_STATE_VALID)){
		BACKUP_ERROR("backup_firmware_prepare: backup is not needed\n");
		return 0;
	}

	/*
	 * BACKUP IS NECESSARRY
	 */
	// clear backup struct
	// if backup process fails, there will be information that backup is invalid
	defaults_struct_bin(&bin_backup);

	// save clared backup info
	rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_backup, sizeof(struct_binary));
	if(rc){
		BACKUP_ERROR("backup_firmware_prepare: backup clean unsuccessful\n");
		return -1;
	}

	// calculate how many iterations are necessary for firmware backup
	cnt = bin_firmware.size/SPIFLASH_SUBSECTOR_SIZE;
	if(bin_firmware.size%SPIFLASH_SUBSECTOR_SIZE) cnt++;

	BACKUP_INFO("backup_firmware_prepare: required iterations = %d\n", cnt);

	return cnt;

}

int backup_firmware_process(ExtMem *extmem, IntMem *intmem, int cnt){

	uint32_t 	rc = 0;
	uint8_t		fwbuffer[SPIFLASH_SUBSECTOR_SIZE];

	rc = intmem->read_data(INTPART_FIRMWARE, (uint32_t)(cnt*SPIFLASH_SUBSECTOR_SIZE), fwbuffer, SPIFLASH_SUBSECTOR_SIZE);
	if(rc){
		BACKUP_ERROR("* intmem read error (%d)\n", rc);
		return -1;
	}

	rc = extmem->write_data(EXTPART_BACKUP, 	(uint32_t)(cnt*SPIFLASH_SUBSECTOR_SIZE), fwbuffer, SPIFLASH_SUBSECTOR_SIZE);
	if(rc){
		BACKUP_ERROR("* extmem write error (%d)\n", rc);
		return -2;
	}

	BACKUP_TRACE("backup_firmware_process: iteration %d successful\n", cnt);

	return 0;

}

int backup_firmware_finish(ExtMem *extmem){

	struct_binary	bin_tmp;
	uint32_t 		rc = 0;

	/*
	 * LOAD FIRMWARE INFO
	 */
	rc = extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &bin_tmp, sizeof(struct_binary));
	if(rc){
		BACKUP_ERROR("backup_firmware_fihish: firmware load unsuccessful\n");
		return -1;
	}

	// mark as valid
	bin_tmp.state = BINSTRUCT_STATE_VALID;

	/*
	 * SAVE TO BACKUP SECTION
	 */
	rc = extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &bin_tmp, sizeof(struct_binary));
	if(rc){
		BACKUP_ERROR("backup_firmware_fihish: backup save unsuccessful\n");
		return -2;
	}

	BACKUP_TRACE("backup_firmware_process: backup save OK\n");

	return 0;
}

#endif /* TARGETS DEFINED */
