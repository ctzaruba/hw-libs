#ifndef CONFIGHASH_H
#define CONFIGHASH_H

#include "mbed.h"

#include "ExtMem.h"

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
		* \param
		* \return
		*/
		static int init(ExtMem* extmem);

		Confighash(){};
		~Confighash(){};

	public:

		static ExtMem* _extmem;

};

#endif /* CONFIGHASH_H */
