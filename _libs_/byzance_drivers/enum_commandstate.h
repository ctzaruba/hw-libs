#ifndef ENUM_COMMANDSTATE_H
#define ENUM_COMMANDSTATE_H

typedef enum : unsigned char {
	COMMANDS_STATE_NONE		= 0x00, // vše ok
	COMMANDS_STATE_ERASE	= 0x01,	// probiha mazani pred uploadem
	COMMANDS_STATE_UPLOAD	= 0x02
} CommandsState_t;


#endif /* ENUM_COMMANDSTATE_H */
