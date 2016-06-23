#ifndef INC_PROTOCOL_H
#define INC_PROTOCOL_H



class Protocol{
public:
	uint32_t car;
	uint32_t var;


	Protocol(){
	};

	Protocol(uint32_t par){
		var = par;
	};

	void FceProtokolu(uint8_t i){
		var = i;
	}
};

#endif
