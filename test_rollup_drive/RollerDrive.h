/*
 * RollerDrive.h
 *
 *  Created on: 10. 11. 2017
 *      Author: Viktor
 */

#ifndef ROLLERDRIVE_H_
#define ROLLERDRIVE_H_

#include "PCA9536.h"



#define ROLLUP_TOP_RELAY_RUN		((uint8_t) 0)
#define ROLLUP_TOP_RELAY_DIR		((uint8_t) 1)

#define ROLLUP_BOTTOM_RELAY_RUN		((uint8_t) 3)
#define ROLLUP_BOTTOM_RELAY_DIR		((uint8_t) 2)



class RollerDrive{
	public:
		RollerDrive(void);
		uint8_t set_poster(uint8_t num);
		uint8_t stop(void);
		uint8_t run_forward(void);
		uint8_t run_backward(void);

	private:
		PCA9536 * 	_expander;


};

#endif /* ROLLERDRIVE_H_ */
