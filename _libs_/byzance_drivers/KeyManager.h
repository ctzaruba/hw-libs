/*
 * KeyManager.h
 *
 *  Created on: 27. 2. 2018
 *      Author: martin
 */

#ifndef BYZANCE_DRIVERS_KEYMANAGER_H_
#define BYZANCE_DRIVERS_KEYMANAGER_H_
#include "struct_config_ioda.h"
#include "Configurator.h"
#include "ExtMem.h"

struct lowpan_nwk_struct{
	uint8_t priority;		//0 - unused; 1 - lowest
	char name[32];
	char key[16];
};

//KeyManager *KeyManager::_instance = NULL;

class KeyManager{
public:
	static KeyManager *instance(ExtMem *mem=NULL){
		if(_instance == NULL){
			printf("creaing new key manager\n");
			_instance = new KeyManager(mem);
		}else{
			//printf("instance not created\n");
		}
		return _instance;
	}

	int get_network(uint8_t i, lowpan_nwk_struct *p){
		printf("getting nwk %d\n",i);
		if((i+1)*sizeof(lowpan_nwk_struct) > SECURE_BLOCK_SIZE)	{
			printf("get index exceeded\n");
			return -1;
		}
		memcpy(p,_secure + i*sizeof(lowpan_nwk_struct),sizeof(lowpan_nwk_struct));
		return 0;
	}

	int set_network(uint8_t i, const char *name, const char key[16]){
		if((i+1)*sizeof(lowpan_nwk_struct) > SECURE_BLOCK_SIZE)	{
			printf("set index exceeded\n");
			return -1;
		}
		printf("saving network %s\n",name);
		lowpan_nwk_struct *p = (lowpan_nwk_struct *)(_secure + i*sizeof(lowpan_nwk_struct));
		strcpy(p->name,name);
		memcpy(p->key,key,16);
		p->priority = 1;
		_save();
		return 0;
	}

	int set_default(){
		memset(_secure,0,SECURE_BLOCK_SIZE);
		_save();
	}

	void print_all_block(){
		for(int i = 0; i< SECURE_BLOCK_SIZE; i++){
			printf("%d\t%02x\t%c\n",i,_secure[i],_secure[i]);
		}
	}

protected:
	KeyManager(ExtMem *mem){
		_extmem = mem;
		_init();
	}

	int _init(uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT){

		int rc = _extmem->read_data(EXTPART_CONFIG, EXTMEM_OFFSET_DEVLIST_COUNTER, _secure, SECURE_BLOCK_SIZE);
		if(rc == EXTMEM_OK){
			_initiased = true;
			int i=0;
			lowpan_nwk_struct *p=(lowpan_nwk_struct *)_secure;
			do{
				if(p->priority != 0){
					_num_of_networks++;
				}
				p=p+sizeof(lowpan_nwk_struct);
			} while(p <= (lowpan_nwk_struct *) (_secure + SECURE_BLOCK_SIZE) );
		}else{
			_initiased = false;
		}
		return rc;
	}

	int _save(uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT){
		int rc = _extmem->secure_write(EXTPART_CONFIG,EXTMEM_OFFSET_DEVLIST_COUNTER,_secure,SECURE_BLOCK_SIZE);
		if(rc == EXTMEM_OK){
			printf("saving OK\n");
		}
		else{
			printf("saving failed\n");
		}
	}



	static KeyManager *_instance;
	char _secure[SECURE_BLOCK_SIZE];
	bool _initiased = false;
	ExtMem *_extmem;
	uint8_t _num_of_networks;

};






#endif /* BYZANCE_DRIVERS_KEYMANAGER_H_ */
