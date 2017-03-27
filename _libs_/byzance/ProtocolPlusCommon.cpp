/*
 * ProtocolPlusCommon.h
 *
 *  Created on: 8. 3. 2017
 *      Author: Viktor
 */


#include "ProtocolPlusCommon.h"


char * print_itf(const ItfEnum_TypeDef itf){
	static char array_itf[20];

	switch(itf){
		case ITF_NRF:
			sprintf(array_itf, "NRF");
			break;
		case ITF_RS485:
			sprintf(array_itf, "485");
			break;
		case ITF_ERROR:
			sprintf(array_itf, "ITF_ERROR");
			break;
		case ITF_UNKNOWN:
			sprintf(array_itf, "ITF_UNKNOWN");
			break;
		default:
			sprintf(array_itf, "ERR: ITF default (%d)", itf);

	}
	return array_itf;
}

char * print_data_type(const PLUS_DATA_TYPE type){
	static char array_type[35];

	switch(type){
		case PLUS_TYPE_USER:
			sprintf(array_type, "TYPE_USER\n");
			break;
		case PLUS_TYPE_ENUM:
			sprintf(array_type,"TYPE_ENUM\n");
			break;
		case PLUS_TYPE_BIN:
			sprintf(array_type, "TYPE_BIN\n");
			break;
		case PLUS_TYPE_BEACON:
			sprintf(array_type, "TYPE_BEACON\n");
			break;
		case PLUS_TYPE_PING:
			sprintf(array_type, "TYPE_PING\n");
			break;
		default:
			sprintf(array_type, "ERR: invalid data typ (%d)\n", type);
	}
	return array_type;
}


