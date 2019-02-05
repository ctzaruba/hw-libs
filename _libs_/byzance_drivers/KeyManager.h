/*
 * KeyManager.h
 *
 *  Created on: 27. 2. 2018
 *      Author: martin
 */

#ifndef BYZANCE_DRIVERS_KEYMANAGER_H_
#define BYZANCE_DRIVERS_KEYMANAGER_H_

#include "Configurator.h"
#include "ExtMem.h"
#include "byzance_debug.h"
#include "ByzanceLogger.h"
#include "mbed.h"

#define KEY_MANAGER_VALID_ROW 			0xe4d1
#define KEY_MANAGER_INVALID_ROW 		0xa9c2

struct lowpan_nwk_struct{
	uint16_t validity;			//magic bytes to check validity
	uint8_t priority;		//0 - unused; 1 - lowest
	char name[32];
	char key[16];
};

class KeyManager{
public:
	static KeyManager *instance(ExtMem *mem=NULL);
	int get_network(uint8_t i, lowpan_nwk_struct *p);

	int set_network(uint8_t i, const char *name, const char key[16]);

	int set_default();

	void print_all_block();

	static bool parse_char2hex(const char key_char[32], char key_bin[16]);

	static bool parse_string2hex(std::string key_str, char key_bin[16]);

	static bool parse_string2nwk(const char *str, lowpan_nwk_struct *nwk);

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
	static void attach_param_changed(void (*function)(void));

	/** TODO add brief
     *
     * TODO add long description
     *
     * @param bool
     *
     */
    template<typename T>
	static void attach_param_changed(T *object, void (T::*member)(void)) {
		_param_changed.attach(object, member);
	}

protected:
	KeyManager(ExtMem *mem);

	int _init(uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);

	int _save(uint32_t ms = CONFIGURATOR_DEFAULT_TIMEOUT);

	lowpan_nwk_struct *_get_network_pointer(uint8_t i);

	static KeyManager *_instance;
	char _secure[EXTMEM_SIZEOF_SECURE_BLOCK];
	bool _initiased = false;
	ExtMem *_extmem;
	uint8_t _num_of_networks;

	// some setting has changed
	static Callback<void(void)>	_param_changed;

};






#endif /* BYZANCE_DRIVERS_KEYMANAGER_H_ */
