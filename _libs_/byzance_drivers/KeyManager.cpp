/*
 * KeyManager.cpp
 *
 *  Created on: 27. 2. 2018
 *      Author: martin
 */
#include "KeyManager.h"

REGISTER_DEBUG(KeyManager);

KeyManager *KeyManager::_instance=NULL;

Callback<void(void)>	KeyManager::_param_changed;

KeyManager::KeyManager(ExtMem *mem){
	_extmem = mem;
	_init();
}

KeyManager *KeyManager::instance(ExtMem *mem){
	if(_instance == NULL){
		__TRACE("creating new key manager\n");
		_instance = new KeyManager(mem);
	}
	return _instance;
}

int KeyManager::get_network(uint8_t i, lowpan_nwk_struct *p){
	__TRACE("getting nwk %d\n",i);
	if((i+1)*sizeof(lowpan_nwk_struct) > EXTMEM_SIZEOF_SECURE_BLOCK)	{
		__ERROR("get index exceeded\n");
		return -1;
	}
	memcpy(p,_secure + i*sizeof(lowpan_nwk_struct),sizeof(lowpan_nwk_struct));
	return 0;
}

lowpan_nwk_struct *KeyManager::_get_network_pointer(uint8_t i){
	__TRACE("getting nwk pointer %d\n",i);
	if((i+1)*sizeof(lowpan_nwk_struct) > EXTMEM_SIZEOF_SECURE_BLOCK)	{
		__WARNING("get index exceeded\n");
		return NULL;
	}
	return (lowpan_nwk_struct *)(_secure + i*sizeof(lowpan_nwk_struct));
}

int KeyManager::set_network(uint8_t i, const char *name, const char key[16]){
	if((i+1)*sizeof(lowpan_nwk_struct) > EXTMEM_SIZEOF_SECURE_BLOCK)	{
		__WARNING("set index exceeded\n");
		return -1;
	}
	__TRACE("saving network %s\n",name);
	lowpan_nwk_struct *p = (lowpan_nwk_struct *)(_secure + i*sizeof(lowpan_nwk_struct));
	strncpy(p->name, name, 16);
	memcpy(p->key, key, 16);
	p->priority = 1;
	p->validity = KEY_MANAGER_VALID_ROW;
	_save();
	return 0;
}

int KeyManager::set_default(){

	__TRACE("start\n");
	memset(_secure,0,EXTMEM_SIZEOF_SECURE_BLOCK);  //set all to zero
	lowpan_nwk_struct *p;
	int i=0;
	p = _get_network_pointer(i);
	while(p != NULL){
		__TRACE("i=%d\n", i);
		p->validity = KEY_MANAGER_INVALID_ROW;	//set all rows as invalid
		strcpy(p->name, DEFAULTS_KEYMANAGER_NAME);
		parse_char2hex(DEFAULTS_KEYMANAGER_KEY, p->key);
		i++;
		p = _get_network_pointer(i);
	}
	_save();	//save it

	__TRACE("end\n");

	// TODO: return unused
	return 0;
}

void KeyManager::print_all_block(){
	for(int i = 0; i< EXTMEM_SIZEOF_SECURE_BLOCK; i++){
		printf("%d\t%02x\t%c\n",i,_secure[i],_secure[i]);
	}
}

int KeyManager::_init(uint32_t ms){

	//TODO: unused
	UNUSED(ms);

	int rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_SECURE_BLOCK, _secure, EXTMEM_SIZEOF_SECURE_BLOCK);
	if(rc == EXTMEM_OK){
		_initiased = true;
		bool sector_is_valid = true;
		int i=0;
		lowpan_nwk_struct *p = _get_network_pointer(i);
		while(p != NULL){
			if(p->validity != KEY_MANAGER_VALID_ROW && p->validity != KEY_MANAGER_INVALID_ROW){
				__WARNING("block is invalid\n");
				sector_is_valid = false;
				break;
			}
			i++;
			p = _get_network_pointer(i);
		}
		if(!sector_is_valid){
			set_default();
		}
	}else{
		__ERROR("error reading from extmem\n");
		_initiased = false;
	}
	return rc;
}

int KeyManager::_save(uint32_t ms){

	//TODO: unused
	UNUSED(ms);

	int rc = _extmem->secure_write(EXTPART_CONFIG,EXTMEM_OFFSET_SECURE_BLOCK,_secure,EXTMEM_SIZEOF_SECURE_BLOCK);
	if(rc == EXTMEM_OK){
		__TRACE("saving OK\n");
	}
	else{
		__ERROR("saving failed\n");
	}

	// notify about change
	if(_param_changed){
		_param_changed.call();
	}

	return rc;
}

// optimised for bootloader
bool KeyManager::parse_char2hex(const char key_char[32], char key_bin[16]){

	for(int i = 0; i<32 ; i++){
        if( (key_char[i] >= '0' && key_char[i] <= '9') || (key_char[i] >= 'a' && key_char[i] <= 'f') || (key_char[i] >= 'A' && key_char[i] <= 'F')){
            continue;
        } else {
            __ERROR("key contains incorrect character = %c\n", key_char[i]);
            return false;
        }
    }

    char temp_str[3];
    for(int i = 0; i<16 ; i++){
		temp_str[0] = key_char[i*2];		//fill upper half
		temp_str[1] = key_char[i*2+1];
		key_bin[i] = strtol(temp_str, NULL, 16);		//convert it and store
	}
	return true;
}

// cannot be used in bootloader because it uses std::string which is about 2.5kB large
bool KeyManager::parse_string2hex(std::string key_str, char key_bin[16]){
    if(key_str.length() != 32){
    	__ERROR("invalid len\n");
        return false;
    }
    for(int i = 0; i<32 ; i++){
        if( (key_str.at(i) >= '0' && key_str.at(i) <= '9') || (key_str.at(i) >= 'a' && key_str.at(i) <= 'f') || (key_str.at(i) >= 'A' && key_str.at(i) <= 'F')){
            continue;
        }else{
            __ERROR("key contains incorrect character = %c\n",key_str.at(i));
            return false;
        }
    }
    char temp_str[3];
    for(int i = 0; i<16 ; i++){
		temp_str[0] = key_str.at(i*2);		//fill upper half
		temp_str[1] = key_str.at(i*2+1);
		key_bin[i] = std::stoi(temp_str,NULL,16);		//convert it and store
	}
	return true;
}

bool KeyManager::parse_string2nwk(const char *str, lowpan_nwk_struct *nwk){
	char *separator_pos = strrchr(str,'-');
	if(separator_pos == NULL){
		__ERROR("missing separator\n");
		return false;
	}
	if(!parse_string2hex(separator_pos+1,nwk->key)){
		__ERROR("error parsing key\n");
		return false;
	}
	memset(nwk->name,0,sizeof( ((lowpan_nwk_struct*)(0))->name ));
	memcpy(nwk->name,str,(separator_pos-str));
	return true;
}

void KeyManager::attach_param_changed(void (*function)(void)) {
	__TRACE("attaching param changed callback\n");
	_param_changed = callback(function);
}
