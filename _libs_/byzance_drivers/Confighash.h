#ifndef CONFIGHASH_H
#define CONFIGHASH_H

#include "mbed.h"

#include "ExtMem.h"

#define DEFAULTS_CONFIGHASH	0

/**
* \class Confighash
* \brief brief TO DO
*
* Long description TO DO
*/
class Confighash {

	public:

		/**
		*
		* @param extmem - pointer to extmem handler
		* @return 0 - ok
		* @return !=0 - error
		*/
		static int init(ExtMem* extmem);

	public:

		/*
		 * Constructor and destructor private
		 */
		Confighash(){};
		~Confighash(){};

		static int update_confighash();

		static int get_confighash(uint32_t* val);

		static ExtMem* _extmem;

		static uint32_t _confighash;

};

#endif /* CONFIGHASH_H */
