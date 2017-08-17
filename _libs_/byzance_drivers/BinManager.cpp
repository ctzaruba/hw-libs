#include "BinManager.h"

//Mutex			BinManager::_lock;
ExtMem*			BinManager::_extmem;
IntMem*			BinManager::_intmem;

struct_binary	BinManager::_bin_buffer;
struct_binary	BinManager::_bin_backup;
struct_binary	BinManager::_bin_firmware;
struct_binary	BinManager::_bin_bootloader;

bin_state		BinManager::_state;

// used for backup procedure
uint32_t 		BinManager::_backup_index;  	// current part
uint32_t 		BinManager::_backup_counter;	// number of all parts

uint32_t		BinManager::_erase_index;
uint32_t		BinManager::_erase_counter;

Callback<void(bin_component_t comp,	bin_state_t state)>	BinManager::_state_changed;

int BinManager::init(ExtMem* extmem, IntMem* intmem){

	int rc = 0;

	_extmem	= extmem;
	_intmem	= intmem;

	_state.bootloader_busy	= 0;
	_state.firmware_busy	= 0;
	_state.backup_busy		= 0;
	_state.buffer_busy		= 0;

	_state.bootloader_perc	= 0;
	_state.firmware_perc	= 0;
	_state.backup_perc		= 0;
	_state.buffer_perc		= 0;

	struct_clean(&_bin_buffer, sizeof(struct_binary));
	struct_clean(&_bin_backup, sizeof(struct_binary));
	struct_clean(&_bin_firmware, sizeof(struct_binary));
	struct_clean(&_bin_bootloader, sizeof(struct_binary));

	_backup_index	= 0;
	_backup_counter	= 0;

	_erase_index	= 0;
	_erase_counter	= 0;

	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER, &_bin_buffer, sizeof(struct_binary));
	if(rc){
		BINMANAGER_ERROR("binmgr: init: init error (code=%d)\n", rc);
		return BINMGR_ERROR_INIT;
	}

	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP, &_bin_backup, sizeof(struct_binary));
	if(rc){
		BINMANAGER_ERROR("binmgr: init: init error (code=%d)\n", rc);
		return BINMGR_ERROR_INIT;
	}

	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &_bin_firmware, sizeof(struct_binary));
	if(rc){
		BINMANAGER_ERROR("binmgr: init: init error (code=%d)\n", rc);
		return BINMGR_ERROR_INIT;
	}

	rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER, &_bin_bootloader, sizeof(struct_binary));
	if(rc){
		BINMANAGER_ERROR("binmgr: init: init error (code=%d)\n", rc);
		return BINMGR_ERROR_INIT;
	}

	rc = set_defaults();
	if(rc>0){
		BINMANAGER_WARNING("binmgr: init: some component set to default\n");
	} else if (rc<0){
		BINMANAGER_ERROR("binmgr: init: some component set to default error\n");
	}

	BINMANAGER_TRACE("binmgr: init: bootloader state:\n");
	show_binary(&_bin_bootloader);
	BINMANAGER_TRACE("binmgr: init: firmware state:\n");
	show_binary(&_bin_firmware);
	BINMANAGER_TRACE("binmgr: init: buffer state:\n");
	show_binary(&_bin_buffer);
	BINMANAGER_TRACE("binmgr: init: backup state:\n");
	show_binary(&_bin_backup);

	/*
	 * If some process failed previously, its restored now
	 */
	restore_processes();

	return BINMGR_OK;
}

int BinManager::_fix_component(bin_component_t comp, bool forced){

	int		rc		= 0;
	bool	erase	= 0;
	bool	correct = 0;

	/********************************
	 *       BOOTLOADER
	 ********************************/
	erase	= 0;
	correct	= 0;

	// check if field should be set to default
	if(!forced){

		if(struct_is_empty(_component_ptr(comp), sizeof(struct_binary))){
			erase = 1;
		} else {

			// check and eventually set to correct
			if(_component_ptr(comp)->state>_BINSTRUCT_STATE_LAST){
				_component_ptr(comp)->state = DEFAULTS_BIN_STATE;
				correct = 1;
			}
		}

	}

	// set to default
	if(erase||forced||correct){
		if(erase||forced){
			defaults_struct_bin(_component_ptr(comp));
		}

		rc = _save_binary(comp);
		if(rc){
			return -1;
		}

		return 1;
	}

	return 0;
}

int BinManager::set_defaults(bool forced){

	int rc		= 0;
	int ret		= 0;

	rc = _fix_component(BIN_COMPONENT_BOOTLOADER, forced);
	if(rc>0){
		ret +=rc;
		BINMANAGER_WARNING("binmgr: bootloader set to default\n");
	} else if (rc<0){
		BINMANAGER_ERROR("binmgr: bootloader set to default error\n");
		return -1;
	}

	rc = _fix_component(BIN_COMPONENT_FIRMWARE, forced);
	if(rc>0){
		ret +=rc;
		BINMANAGER_WARNING("binmgr: firmware set to default\n");
	} else if (rc<0){
		BINMANAGER_ERROR("binmgr: firmware set to default error\n");
		return -2;
	}

	rc = _fix_component(BIN_COMPONENT_BACKUP, forced);
	if(rc>0){
		ret +=rc;
		BINMANAGER_WARNING("binmgr: backup set to default\n");
	} else if (rc<0){
		BINMANAGER_ERROR("binmgr: backup set to default error\n");
		return -3;
	}

	rc = _fix_component(BIN_COMPONENT_BUFFER, forced);
	if(rc>0){
		ret +=rc;
		BINMANAGER_WARNING("binmgr: buffer set to default\n");
	} else if (rc<0){
		BINMANAGER_ERROR("binmgr: buffer set to default error\n");
		return -4;
	}

	return ret;


}

int BinManager::get_version_name(bin_component_t comp, char* val){

	*val = _component_ptr(comp)->version_name;

	return BINMGR_OK;
}

int BinManager::get_version_major(bin_component_t comp, char* val){

	*val = _component_ptr(comp)->version_major;

	return BINMGR_OK;
}

int BinManager::get_version_minor(bin_component_t comp, char* val){

	*val = _component_ptr(comp)->version_minor;

	return BINMGR_OK;
}

int BinManager::get_version_patch(bin_component_t comp, char* val){

	*val = _component_ptr(comp)->version_patch;

	return BINMGR_OK;
}

int BinManager::get_version_ascii(bin_component_t comp, char* val){

	// TODO: add ascii implementation

	return BINMGR_OK;
}

int BinManager::get_size(bin_component_t comp, uint32_t* val){

	*val = _component_ptr(comp)->size;

	return BINMGR_OK;
}

int BinManager::get_crc(bin_component_t comp, uint32_t* val){

	*val = _component_ptr(comp)->crc;

	return BINMGR_OK;
}

int BinManager::get_timestamp(bin_component_t comp, uint32_t* val){

	*val = _component_ptr(comp)->timestamp;

	return BINMGR_OK;
}

int BinManager::get_build_id(bin_component_t comp, char* val){

	strcpy(val, _component_ptr(comp)->build_id);

	return BINMGR_OK;
}

int BinManager::get_name(bin_component_t comp, char* val){

	strcpy(val, _component_ptr(comp)->name);

	return BINMGR_OK;
}

int BinManager::get_state(bin_component_t comp, bin_state_t* val){

	*val = _component_ptr(comp)->state;

	return BINMGR_OK;
}

int BinManager::set_version_name(bin_component_t comp, char val){

	int rc = 0;

	// parameter has changed
	if(val!=_component_ptr(comp)->version_name){
		// save it
		_component_ptr(comp)->version_name = val;
		rc = _save_binary(comp);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}
	}

	return BINMGR_OK;

}

int BinManager::set_version_major(bin_component_t comp, char val){

	int rc = 0;

	// parameter has changed
	if(val!=_component_ptr(comp)->version_major){
		// save it
		_component_ptr(comp)->version_major = val;
		rc = _save_binary(comp);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}
	}

	return BINMGR_OK;

}

int BinManager::set_version_minor(bin_component_t comp, char val){

	int rc = 0;

	// parameter has changed
	if(val!=_component_ptr(comp)->version_minor){
		// save it
		_component_ptr(comp)->version_minor = val;
		rc = _save_binary(comp);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}
	}

	return BINMGR_OK;

}

int BinManager::set_version_patch(bin_component_t comp, char val){

	int rc = 0;

	// parameter has changed
	if(val!=_component_ptr(comp)->version_patch){
		// save it
		_component_ptr(comp)->version_patch = val;
		rc = _save_binary(comp);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}
	}

	return BINMGR_OK;

}

int BinManager::set_size(bin_component_t comp, uint32_t val){

	int rc = 0;

	// parameter has changed
	if(val!=_component_ptr(comp)->size){
		// save it
		_component_ptr(comp)->size = val;
		rc = _save_binary(comp);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}
	}

	return BINMGR_OK;

}

int BinManager::set_crc(bin_component_t comp, uint32_t val){

	int rc = 0;

	// parameter has changed
	if(val!=_component_ptr(comp)->crc){
		// save it
		_component_ptr(comp)->crc = val;
		rc = _save_binary(comp);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}
	}

	return BINMGR_OK;
}

int BinManager::set_timestamp(bin_component_t comp, uint32_t val){

	int rc = 0;

	// parameter has changed
	if(val!=_component_ptr(comp)->timestamp){
		// save it
		_component_ptr(comp)->timestamp = val;
		rc = _save_binary(comp);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}
	}

	return BINMGR_OK;
}

int BinManager::set_build_id(bin_component_t comp, char* val){

	int rc = 0;

	// parameter has changed
	if(strcmp(val, _component_ptr(comp)->build_id)!=0){
		// save it
		strcpy(_component_ptr(comp)->build_id, val);
		rc = _save_binary(comp);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}
	}

	return BINMGR_OK;
}

int BinManager::set_name(bin_component_t comp, char* val){

	int rc = 0;

	// parameter has changed
	if(strcmp(val, _component_ptr(comp)->name)!=0){
		// save it
		strcpy(_component_ptr(comp)->name, val);
		rc = _save_binary(comp);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}
	}

	return BINMGR_OK;
}

int BinManager::set_state(bin_component_t comp, bin_state_t val){

	int rc = 0;

	// parameter has changed
	if(val!=_component_ptr(comp)->state){

		BINMANAGER_DEBUG("binmgr: state of comp = %d has changed from %d to %d\n", comp, _component_ptr(comp)->state, val);

		_component_ptr(comp)->state = val;
		rc = _save_binary(comp);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}

		// call state changed callback
		if(_state_changed){
			_state_changed.call(comp, val);
		}

	} else {
		BINMANAGER_TRACE("binmgr: state of comp = %d is %d (unchanged)\n", comp, val);
	}

	return BINMGR_OK;
}

int BinManager::yield(){

	int rc = 0;

	// if some components needs attention, rc!=0

	rc += _backup_function();

	rc += _erase_function();

	return rc;

}

int BinManager::restore_processes(){

	int rc = 0;
	int ret = 0;

	// do backup if backup is invalid
	if(_bin_backup.state==BINSTRUCT_STATE_INVALID){
		BINMANAGER_WARNING("binmgr: restore_processes: backup process wasn't sucesfully finished, finishing now\n");

		rc = BinManager::backup_start();
		if(rc == BINMGR_BACKUP_STARTED){

			BINMANAGER_WARNING("binmgr: restore_processes: backup started\n");

			// yield until BinManager needs to yield
			do{
				rc = BinManager::yield();
			} while(rc);

			BINMANAGER_WARNING("binmgr: restore_processes: backup finished\n");

			ret++;

		} else if (rc == BINMGR_SKIPPED){

			BINMANAGER_WARNING("binmgr: restore_processes: no backup is needed\n");

		} else {

			BINMANAGER_ERROR("binmgr: restore_processes: backup error = %d\n", rc);

		}
	}

	// erase memory
	if(_bin_buffer.state==BINSTRUCT_STATE_ERASING){
		BINMANAGER_WARNING("binmgr: restore_processes: erase memory process wasn't sucesfully finished, finishing now\n");

		buffer_erase(EXTMEM_SIZEOF_BUFFER);

		// yield until BinManager needs to yield
		do{
			rc = BinManager::yield();
		} while(rc);

		BINMANAGER_WARNING("binmgr: restore_processes: erase finished\n");

		ret++;

		return ret;
	}

	return rc;

}

int BinManager::fix_build_id(const char* build_id){

	int rc = 0;

	// check if BUILD_ID of running program is the same as in flash
	if((strcmp(build_id, _bin_firmware.build_id)) != 0){

		// expected and currently running ID's are different
		BINMANAGER_DEBUG("binmgr: fix_bid: previous id = %s, current id = %s\n", _bin_firmware.build_id, build_id);

		_bin_firmware.version_name	= '?';
		_bin_firmware.version_major	= 0;
		_bin_firmware.version_minor	= 0;
		_bin_firmware.version_patch	= 0;
		_bin_firmware.size 			= INTMEM_SIZEOF_FIRMWARE;
		_bin_firmware.crc 			= 0;
		_bin_firmware.timestamp 	= 0;
		strncpy(_bin_firmware.build_id, build_id, BINARY_BUILD_ID_MAX_LENGTH - 1);
		strcpy(_bin_firmware.name, "ST-LINK FIRMWARE");

		set_state(BIN_COMPONENT_FIRMWARE, BINSTRUCT_STATE_VALID);

		BINMANAGER_DEBUG("binmgr: fix_bid: new firmware info:\n");
		show_binary(&_bin_firmware);

		// save changes
		rc = _save_binary(BIN_COMPONENT_FIRMWARE);
		if(rc){
			BINMANAGER_ERROR("binmgr: fix_bid: extmem write error, catastrophic failure (code=%d)\n", rc);
			return BINMGR_ERROR_MEMORY;
		}

		return BINMGR_FIXED;

	}

	BINMANAGER_INFO("binmgr: fix_bid: build ID check OK\n");
	return BINMGR_OK;

}

int BinManager::fix_bootloader(const char name, const char major, const char minor, const char patch){

	int rc = 0;

	bool bootloader_changed = 0;

	// version has changed
	if(name  != _bin_bootloader.version_name)	bootloader_changed++;
	if(major != _bin_bootloader.version_major)	bootloader_changed++;
	if(minor != _bin_bootloader.version_minor)	bootloader_changed++;
	if(patch != _bin_bootloader.version_patch)	bootloader_changed++;

	if(bootloader_changed){

		_bin_bootloader.version_name	= name;
		_bin_bootloader.version_major	= major;
		_bin_bootloader.version_minor	= minor;
		_bin_bootloader.version_patch	= patch;
		_bin_bootloader.size 			= INTMEM_SIZEOF_BOOTLOADER;
		_bin_bootloader.crc 			= 0;
		_bin_bootloader.timestamp 		= 0;
		char buffer[32];
		sprintf(buffer, "%c%d.%d.%d", name, major, minor, patch);
		strcpy(_bin_bootloader.build_id, buffer);
		strcpy(_bin_bootloader.name, "ST-LINK BOOTLOADER");
		_bin_bootloader.state = BINSTRUCT_STATE_VALID;

		rc = _save_binary(BIN_COMPONENT_BOOTLOADER);
		if(rc){
			return BINMGR_ERROR_MEMORY;
		}

		return BINMGR_FIXED;
	}

	BINMANAGER_INFO("binmgr: fix_bid: build ID check OK\n");
	return BINMGR_OK;
}

int BinManager::backup_start(bool check_build_id){

	int rc;

	if(_state.backup_busy){
		BINMANAGER_WARNING("binmgr: backup: already in progress\n");
		return BINMGR_ERROR_BUSY;
	}

	/*
	 * if buffer is busy during update
	 * (probably because of running upload)
	 * don't start backup process
	 * in all cases backup should be valid from constructor
	 */
	if(_state.buffer_busy){
		BINMANAGER_WARNING("binmgr: backup: buffer is busy - probably erasing or uploading data\n");
		return BINMGR_ERROR_BUSY;
	}

	// backup file is invalid or current backup doesn't match running firmware
	if((_bin_backup.state!=BINSTRUCT_STATE_VALID)||(check_build_id&&(strcmp(_bin_firmware.build_id, _bin_backup.build_id)!=0))){

		BINMANAGER_WARNING("binmgr: backup: backup is invalid, starting procedure\n");

		//rc = backup_firmware_prepare(_extmem);
		rc = _backup_prepare();
		if(rc==0){

			BINMANAGER_WARNING("binmgr: backup: already backed up\n");
			//_bin_backup.state	= BINSTRUCT_STATE_VALID;
			set_state(BIN_COMPONENT_BACKUP, BINSTRUCT_STATE_VALID);
			_state.backup_busy	= false;

			return -1;

		} else if (rc<0){

			BINMANAGER_ERROR("binmgr: init: backup fail %d\n", rc);
			//_bin_backup.state	= BINSTRUCT_STATE_INVALID;
			set_state(BIN_COMPONENT_BACKUP, BINSTRUCT_STATE_INVALID);
			_state.backup_busy	= false;

			return BINMGR_ERROR_FAILED;

		} else {

			_backup_index 	= 0;
			_backup_counter = rc;

			BINMANAGER_WARNING("binmgr: init: has started, cnt = %d\n", rc);
			//_bin_backup.state = BINSTRUCT_STATE_INVALID;
			set_state(BIN_COMPONENT_BACKUP, BINSTRUCT_STATE_INVALID);
			_state.backup_busy	= true;

			return BINMGR_BACKUP_STARTED;

		}

	}

	BINMANAGER_WARNING("binmgr: fix_bootloader: bootloader is valid\n");

	return BINMGR_SKIPPED;
}

int BinManager::backup_stop(){

	//_bin_backup.state	= BINSTRUCT_STATE_INVALID;
	set_state(BIN_COMPONENT_BACKUP, BINSTRUCT_STATE_INVALID);
	_state.backup_busy	= false;
	_state.backup_perc	= 0;

	return 0;

}

int BinManager::buffer_check(struct_binary* bin){

	int rc = 0;

	// compare with requested struct
	// return how many bytes are different
	rc = struct_compare(&_bin_buffer, bin, sizeof(struct_binary));

	return rc;

}

int BinManager::buffer_prepare(struct_binary* bin){

	bool needs_erase = false;

	// keep state of original bin
	_copy_binary(BIN_COMPONENT_BUFFER, bin, 0);

	show_binary(BIN_COMPONENT_BUFFER);

	// buffer wasnt erased earlier -> do it now
	if(_bin_buffer.state != BINSTRUCT_STATE_ERASED){

		buffer_erase(bin->size);

		BINMANAGER_INFO("binmgr: buffer_prepare: erase extmem from index 0x%02X, num=0x%02X\n", _erase_index, _erase_counter);

	}

	return BINMGR_OK;
}

void BinManager::buffer_erase(uint32_t size){

	_erase_index	= _extmem->calculate_subsector_index(EXTPART_BUFFER);

	// end
	_erase_counter	= _extmem->calculate_subsector_index(EXTPART_BUFFER + size);
	// minus begin
	_erase_counter -= _extmem->calculate_subsector_index(EXTPART_BUFFER);

	// TODO: ne nutně ++
	_erase_counter++;

	// set erasing flag
	set_state(BIN_COMPONENT_BUFFER, BINSTRUCT_STATE_ERASING);
	_state.buffer_busy	= true;

	return;
}

bool BinManager::is_busy(bin_component_t comp){

	switch(comp){
		case BIN_COMPONENT_BOOTLOADER:
			return _state.bootloader_busy;
		case BIN_COMPONENT_FIRMWARE:
			return _state.firmware_busy;
		case BIN_COMPONENT_BACKUP:
			return _state.backup_busy;
		case BIN_COMPONENT_BUFFER:
			return _state.buffer_busy;
	}

	return 0;
}

bool BinManager::is_busy(){

	if(_state.bootloader_busy){
		return true;
	}

	if(_state.firmware_busy){
		return true;
	}

	if(_state.backup_busy){
		return true;
	}

	if(_state.buffer_busy){
		return true;
	}

	return false;
}

bool BinManager::set_busy(bin_component_t comp, bool busy){

	switch(comp){
		case BIN_COMPONENT_BOOTLOADER:
			_state.bootloader_busy = busy;
			break;
		case BIN_COMPONENT_FIRMWARE:
			_state.firmware_busy = busy;
			break;
		case BIN_COMPONENT_BACKUP:
			_state.backup_busy = busy;
			break;
		case BIN_COMPONENT_BUFFER:
			_state.buffer_busy = busy;
			break;
	}

	return 0;
}

bool BinManager::get_progress(bin_component_t comp, uint8_t* val){

	switch(comp){
		case BIN_COMPONENT_BOOTLOADER:
			*val = _state.bootloader_perc;
			BINMANAGER_TRACE("binmgr: get_progress: bootloader = %d\n", _state.bootloader_perc);
			return 0;
		case BIN_COMPONENT_FIRMWARE:
			*val = _state.firmware_perc;
			BINMANAGER_TRACE("binmgr: get_progress: firmware = %d\n", _state.firmware_perc);
			return 0;
		case BIN_COMPONENT_BACKUP:
			*val = _state.backup_perc;
			BINMANAGER_TRACE("binmgr: get_progress: backup = %d\n", _state.backup_perc);
			return 0;
		case BIN_COMPONENT_BUFFER:
			*val = _state.buffer_perc;
			BINMANAGER_TRACE("binmgr: get_progress: buffer = %d\n", _state.buffer_perc);
			return 0;
	}

	*val = 0;

	return 1;

}

bool BinManager::set_progress(bin_component_t comp, uint8_t val){

	switch(comp){
		case BIN_COMPONENT_BOOTLOADER:
			_state.bootloader_perc = val;
			BINMANAGER_TRACE("binmgr: set_progress: bootloader = %d\n", _state.bootloader_perc);
			return 0;
		case BIN_COMPONENT_FIRMWARE:
			_state.firmware_perc = val;
			BINMANAGER_TRACE("binmgr: set_progress: firmware = %d\n", _state.firmware_perc);
			return 0;
		case BIN_COMPONENT_BACKUP:
			_state.backup_perc = val;
			BINMANAGER_TRACE("binmgr: set_progress: backup = %d\n", _state.backup_perc);
			return 0;
		case BIN_COMPONENT_BUFFER:
			_state.buffer_perc = val;
			BINMANAGER_TRACE("binmgr: set_progress: buffer = %d\n", _state.buffer_perc);
			return 0;
	}

}

bool BinManager::get_bin_info(bin_component_t comp, struct_binary* bin){

	memcpy(bin, _component_ptr(comp), sizeof(struct_binary));

	return 0;
}

void BinManager::show_binary(bin_component_t comp){

	BINMANAGER_DEBUG("binmgr: *** component = %d ***\n", comp);

	show_binary(_component_ptr(comp));
}

void BinManager::show_binary(struct_binary* bin){
	BINMANAGER_DEBUG("binmgr: *** bin overview begin ***\n");
	BINMANAGER_DEBUG("binmgr: - version:	\t %c%d.%d.%d\n",	bin->version_name, bin->version_major, bin->version_minor, bin->version_patch);
	BINMANAGER_DEBUG("binmgr: - size:		\t %d bytes\n", 	bin->size);
	BINMANAGER_DEBUG("binmgr: - crc:		\t 0x%08X\n", 		bin->crc);
	BINMANAGER_DEBUG("binmgr: - timestamp:\t %u\n",				bin->timestamp);
	BINMANAGER_DEBUG("binmgr: - build_id:	\t %s\n",			bin->build_id);
	BINMANAGER_DEBUG("binmgr: - name:		\t %s\n",			bin->name);
	BINMANAGER_DEBUG("binmgr: - state:		\t %d\n",			bin->state);
	BINMANAGER_DEBUG("binmgr: *** bin overview end ***\n");
}

int BinManager::_backup_prepare(){

	uint32_t	cnt = 0;
	int 		rc = 0;

	/*
	 * CHECK AND REPAIR BIN SIZE
	 */
	// MCU program size is not set -> assume to full MCU flash size
	if((_bin_firmware.size == 0x00000000)||(_bin_firmware.size == 0xFFFFFFFF)){
		_bin_firmware.size = INTMEM_SIZEOF_FIRMWARE;
		BINMANAGER_WARNING("binmgr: _backup_prepare: unknown firmware size, assumed to %d bytes\n", _bin_firmware.size);

		// save firmware bin with corrected size
		rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE, &_bin_firmware, sizeof(struct_binary));
		if(rc){
			BINMANAGER_ERROR("binmgr: _backup_prepare: firmware write unsuccessful\n");
			return -1;
		}
	}

	// binary is bigger than real FIRMWARE section
	if(_bin_firmware.size>INTMEM_SIZEOF_FIRMWARE) {
		BINMANAGER_ERROR("binmgr: _backup_prepare: firmware is too big (%d, max %d)\n", _bin_firmware.size, INTMEM_SIZEOF_FIRMWARE);
		return -2;
	}

	/*
	 * FROM NOW FIRMWARE IS VALID, show it
	 */
	BINMANAGER_TRACE("binmgr: _backup_prepare: build_id=%s, size=%d\n", _bin_firmware.build_id, _bin_firmware.size);
	show_binary(&_bin_firmware);

	/*
	 * FIRMWARE IS BACKED UP AND BACKUP IS VALID?
	 */
	if((_bin_backup.build_id == _bin_firmware.build_id) && (_bin_backup.state==BINSTRUCT_STATE_VALID)){
		BINMANAGER_ERROR("binmgr: _backup_prepare: backup is not needed\n");
		return 0;
	}

	// switch to invalid and save
	set_state(BIN_COMPONENT_BACKUP, BINSTRUCT_STATE_INVALID);

	// calculate how many iterations are necessary for firmware backup
	cnt = _bin_firmware.size/SPIFLASH_SUBSECTOR_SIZE;
	if(_bin_firmware.size%SPIFLASH_SUBSECTOR_SIZE) cnt++;

	BINMANAGER_INFO("binmgr: _backup_prepare: required iterations = %d\n", cnt);

	return cnt;

}

int BinManager::_backup_function(){

	int rc = 0;

	/*
	 * PERFORM BACKUP PROCEDURE
	 */
	if(_state.backup_busy){ // možné ověření na invalid

		// backup required part
		if(_backup_index<_backup_counter){

			uint8_t		fwbuffer[SPIFLASH_SUBSECTOR_SIZE];

			rc = _intmem->read_data(INTPART_FIRMWARE, (uint32_t)(_backup_index*SPIFLASH_SUBSECTOR_SIZE), fwbuffer, SPIFLASH_SUBSECTOR_SIZE);
			if(rc){
				set_state(BIN_COMPONENT_BACKUP, BINSTRUCT_STATE_INVALID);
				_state.backup_busy	= false;
				_state.backup_perc	= 0;
				BINMANAGER_ERROR("binmgr: _backup_function: backup procedure failed during step %d/%d\n", _backup_index, _backup_counter);
				return -1;
			}

			rc = _extmem->write_data(EXTPART_BACKUP, 	(uint32_t)(_backup_index*SPIFLASH_SUBSECTOR_SIZE), fwbuffer, SPIFLASH_SUBSECTOR_SIZE);
			if(rc){
				set_state(BIN_COMPONENT_BACKUP, BINSTRUCT_STATE_INVALID);
				_state.backup_busy	= false;
				_state.backup_perc	= 0;
				BINMANAGER_ERROR("binmgr: _backup_function: backup procedure failed during step %d/%d\n", _backup_index, _backup_counter);
				return -2;
			}

			uint32_t tmp32 = (100*_backup_index)/_backup_counter;
			_state.backup_perc = (uint8_t)tmp32;

			_backup_index++;

			BINMANAGER_DEBUG("binmgr: _backup_function: backup step %d/%d OK, progress=%d%%\n", _backup_index, _backup_counter, _state.backup_perc);

			return 1;

		}

		// backup is finished, switch to finish procedure
		else if(_backup_index==_backup_counter){

			// copy firmware struct to backup struct
			_copy_binary(BIN_COMPONENT_BACKUP, BIN_COMPONENT_FIRMWARE);

			// mark as valid and automatically save
			set_state(BIN_COMPONENT_BACKUP, BINSTRUCT_STATE_VALID);

			_state.backup_busy	= false;
			_state.backup_perc	= 0;
			BINMANAGER_WARNING("binmgr: _backup_function: backup finished\n");

		}
	}

	return 0;

}

int BinManager::_erase_function(){

	if(_bin_buffer.state == BINSTRUCT_STATE_ERASING){

		/*
		 * Buffer erase in progress
		 */
		if(_erase_index<_erase_counter){
			// todo: pak to bude debug
			BINMANAGER_INFO("binmgr: _erase_function: erasing subsector no. 0x%08X\n", _erase_index);
			_extmem->erase_subsectors(_erase_index, 1);
			_erase_index++;

			_state.buffer_busy = true;
			_state.buffer_perc = (100*_erase_index)/_erase_counter;

			return 1;

		/*
		 * Buffer erase done
		 */
		} else {

			BINMANAGER_WARNING("binmgr: _erase_function: erased = %d bytes\n", _erase_counter*_extmem->get_subsector_size());

			set_state(BIN_COMPONENT_BUFFER, BINSTRUCT_STATE_ERASED);
			_state.buffer_busy	= false;
			_state.buffer_perc	= 0;

		}

	}

	return 0;
}

int BinManager::_save_binary(bin_component_t comp){

	int rc = 0;

	switch(comp){
	case BIN_COMPONENT_BOOTLOADER:
		rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BOOTLOADER,	&_bin_bootloader, sizeof(struct_binary));
		BINMANAGER_DEBUG("binmgr: _save_binary: bootloader struct has been saved\n");
		break;
	case BIN_COMPONENT_FIRMWARE:
		rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_FIRMWARE,	&_bin_firmware, sizeof(struct_binary));
		BINMANAGER_DEBUG("binmgr: _save_binary: firmware struct has been saved\n");
		break;
	case BIN_COMPONENT_BACKUP:
		rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BACKUP,		&_bin_backup, sizeof(struct_binary));
		BINMANAGER_DEBUG("binmgr: _save_binary: backup  struct has been saved\n");
		break;
	case BIN_COMPONENT_BUFFER:
		rc = _extmem->secure_write(EXTPART_CONFIG, EXTMEM_OFFSET_STRUCT_BUFFER,		&_bin_buffer, sizeof(struct_binary));
		BINMANAGER_DEBUG("binmgr: _save_binary: buffer  struct has been saved\n");
		break;
	}

	return rc;

}

void BinManager::_copy_binary(bin_component_t dest, bin_component_t src, bool copy_state){

	bin_state_t tmp_state;

	if(copy_state){
		// original state of destination before memcpy
		tmp_state = _component_ptr(dest)->state;
	}

	// copy from source to destination included state
	memcpy(_component_ptr(dest), _component_ptr(src), sizeof(struct_binary));

	// restore previous state
	_component_ptr(dest)->state = tmp_state;

	if(copy_state){
		// state of destination has changed during memcpy
		if(tmp_state!=_component_ptr(src)->state){

			// call set state function with new state
			set_state(dest, _component_ptr(src)->state);
		}
	}
}

void BinManager::_copy_binary(bin_component_t dest, struct_binary* src, bool copy_state){

	bin_state_t tmp_state;

	if(copy_state){
		// original state of destination before memcpy
		tmp_state = _component_ptr(dest)->state;
	}

	// copy from source to destination included state
	memcpy(_component_ptr(dest), src, sizeof(struct_binary));

	// restore previous state
	_component_ptr(dest)->state = tmp_state;

	if(copy_state){
		// state of destination has changed during memcpy
		if(tmp_state!=src->state){

			// call set state function with new state
			set_state(dest, src->state);
		}
	}
}

struct_binary* BinManager::_component_ptr(bin_component_t comp){

	switch(comp){
	case BIN_COMPONENT_BOOTLOADER:
		return &_bin_bootloader;
	case BIN_COMPONENT_FIRMWARE:
		return &_bin_firmware;
	case BIN_COMPONENT_BACKUP:
		return &_bin_backup;
	case BIN_COMPONENT_BUFFER:
		return &_bin_buffer;
	}

	return NULL;
}

bool BinManager::_set_busy(bin_component_t comp){

}

void BinManager::attach_state_changed(void (*function)(bin_component_t comp, bin_state_t state)) {
	BINMANAGER_TRACE("binmgr: attaching state changed callback\n");
	_state_changed = callback(function);
}

void BinManager::attach_led_blink(void (*function)(void)) {
	BINMANAGER_TRACE("binmgr: attaching led blink callback\n");
	_led_blink = callback(function);
}
