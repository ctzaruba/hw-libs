#include "byzance.h"

#define TOMAS_ZARUBA	0x87654321

char data;

void init(){

	// sahnu nekam do prdele na pamet
	// mela by zacit blikat cervena LED
	//data = *(__IO uint8_t *)(TOMAS_ZARUBA);

	__TOMAS_ZARUBA__
}



