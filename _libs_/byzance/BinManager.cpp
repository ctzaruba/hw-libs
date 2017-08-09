#if defined(TARGET_BYZANCE_YODAG2) || \
	defined(TARGET_BYZANCE_YODAG3E)

#include "BinManager.h"

Mutex			BinManager::_lock;
ExtMem*			BinManager::_extmem;

struct_binary	BinManager::_bin_buffer;
struct_binary	BinManager::_bin_backup;
struct_binary	BinManager::_bin_firmware;
struct_binary	BinManager::_bin_bootloader;

int BinManager::init(ExtMem* extmem){

	_extmem = extmem;

	int rc = 0;

	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &_bin_buffer, sizeof(struct_binary));
	if(rc){
		BINMANAGER_ERROR("binmanager: init: init error (code=%d)\n", rc);
		return -1;
	}

	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &_bin_backup, sizeof(struct_binary));
	if(rc){
		BINMANAGER_ERROR("binmanager: init: init error (code=%d)\n", rc);
		return -2;
	}

	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &_bin_firmware, sizeof(struct_binary));
	if(rc){
		BINMANAGER_ERROR("binmanager: init: init error (code=%d)\n", rc);
		return -3;
	}

	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &_bin_bootloader, sizeof(struct_binary));
	if(rc){
		BINMANAGER_ERROR("binmanager: init: init error (code=%d)\n", rc);
		return -4;
	}

	return 0;
}

int BinManager::fix_build_id(const char* build_id){

	int rc = 0;

	// check if BUILD_ID of running program is the same as in flash
	if((strcmp(build_id, _bin_firmware.build_id)) != 0){

		// expected and currently running ID's are different
		BINMANAGER_DEBUG("binmanager: fix_bid: previous id = %s, current id = %s\n", _bin_firmware.build_id, build_id);

		_bin_firmware.version_name	= '?';
		_bin_firmware.version_major	= 0;
		_bin_firmware.version_minor	= 0;
		_bin_firmware.version_patch	= 0;
		_bin_firmware.size 			= INTMEM_SIZEOF_FIRMWARE;
		_bin_firmware.crc 			= 0;
		_bin_firmware.timestamp 	= 0;
		strncpy(_bin_firmware.build_id, build_id, BINARY_BUILD_ID_MAX_LENGTH - 1);
		strcpy(_bin_firmware.name, "ST-LINK FIRMWARE");
		_bin_firmware.state = BINSTRUCT_STATE_VALID;

		BINMANAGER_DEBUG("binmanager: fix_bid: new firmware info:\n");
		show_binary(&_bin_firmware);

		// save changes
		rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &_bin_firmware, sizeof(struct_binary));
		if(rc){
			BINMANAGER_ERROR("binmanager: fix_bid: extmem write error, catastrophic failure (code=%d)\n", rc);
			return -1;
		}

		return 1;

	}

	BINMANAGER_INFO("binmanager: fix_bid: build ID check OK\n");
	return 0;

}


#endif /* TARGETS DEFINED */
