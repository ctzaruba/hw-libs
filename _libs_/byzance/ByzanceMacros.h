#ifndef BYZANCEMACROS_H
#define BYZANCEMACROS_H

#include "ByzanceSerializer.h"
#include "ByzanceParser.h"
#include "ByzanceMessageInputRegistration.h"
#include "ByzanceAnalogInputRegistration.h"
#include "ByzanceDigitalInputRegistration.h"
#include "ByzanceTypes.h"

// COMMON MACROS
#if !defined(__BUILD_ID__)
    #define __BUILD_ID__ UNKNOWN_BUILD_ID
#endif

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

#define BYZANCE_UNUSED_ARG(x) (void)(x)

// DIGITAL IN

#define BYZANCE_DIGITAL_IN(NAME, METHOD)\
void digital_input_ ## NAME (bool value) {\
    METHOD\
}\
ByzanceDigitalInputRegistration digital_input_ ## NAME ## _registration( #NAME, digital_input_ ## NAME );\

// DIGITAL OUT

#define BYZANCE_DIGITAL_OUT(NAME)\
void NAME (bool arg) {\
    ByzanceCore::digital_output_set_value( #NAME, arg );\
}

// ANALOG IN

#define BYZANCE_ANALOG_IN(NAME, METHOD)\
void analog_input_ ## NAME (float value) {\
    METHOD\
}\
ByzanceAnalogInputRegistration analog_input_ ## NAME ## _registration( #NAME, analog_input_ ## NAME );\

// ANALOG OUT

#define BYZANCE_ANALOG_OUT(NAME)\
void NAME (float arg) {\
    ByzanceCore::analog_output_set_value( #NAME, arg );\
}

// MESSAGE IN

#define BYZANCE_MESSAGE_IN_1A(NAME, ARG1, METHOD)\
void message_input_ ## NAME (ByzanceParser* byzanceParser) {\
    ARG1 arg1 = byzanceParser->get ## ARG1(1);\
    METHOD\
    ARG1 ## Free(arg1);\
}\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME );

#define BYZANCE_MESSAGE_IN_2A(NAME, ARG1, ARG2, METHOD)\
void message_input_ ## NAME (ByzanceParser* byzanceParser) {\
    ARG1 arg1 = byzanceParser->get ## ARG1(1);\
    ARG2 arg2 = byzanceParser->get ## ARG2(2);\
    METHOD\
    ARG1 ## Free(arg1);\
    ARG2 ## Free(arg2);\
}\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME );

#define BYZANCE_MESSAGE_IN_3A(NAME, ARG1, ARG2, ARG3, METHOD)\
void message_input_ ## NAME (ByzanceParser* byzanceParser) {\
    ARG1 arg1 = byzanceParser->get ## ARG1(1);\
    ARG2 arg2 = byzanceParser->get ## ARG2(2);\
    ARG3 arg3 = byzanceParser->get ## ARG3(3);\
    METHOD\
    ARG1 ## Free(arg1);\
    ARG2 ## Free(arg2);\
    ARG3 ## Free(arg3);\
}\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME );

#define BYZANCE_MESSAGE_IN_4A(NAME, ARG1, ARG2, ARG3, ARG4, METHOD)\
void message_input_ ## NAME (ByzanceParser* byzanceParser) {\
    ARG1 arg1 = byzanceParser->get ## ARG1(1);\
    ARG2 arg2 = byzanceParser->get ## ARG2(2);\
    ARG3 arg3 = byzanceParser->get ## ARG3(3);\
    ARG4 arg4 = byzanceParser->get ## ARG4(4);\
    METHOD\
    ARG1 ## Free(arg1);\
    ARG2 ## Free(arg2);\
    ARG3 ## Free(arg3);\
    ARG4 ## Free(arg4);\
}\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME );

#define BYZANCE_MESSAGE_IN_5A(NAME, ARG1, ARG2, ARG3, ARG4, ARG5, METHOD)\
void message_input_ ## NAME (ByzanceParser* byzanceParser) {\
    ARG1 arg1 = byzanceParser->get ## ARG1(1);\
    ARG2 arg2 = byzanceParser->get ## ARG2(2);\
    ARG3 arg3 = byzanceParser->get ## ARG3(3);\
    ARG4 arg4 = byzanceParser->get ## ARG4(4);\
    ARG5 arg5 = byzanceParser->get ## ARG5(5);\
    METHOD\
    ARG1 ## Free(arg1);\
    ARG2 ## Free(arg2);\
    ARG3 ## Free(arg3);\
    ARG4 ## Free(arg4);\
    ARG5 ## Free(arg5);\
}\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME );

#define BYZANCE_MESSAGE_IN_6A(NAME, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, METHOD)\
void message_input_ ## NAME (ByzanceParser* byzanceParser) {\
    ARG1 arg1 = byzanceParser->get ## ARG1(1);\
    ARG2 arg2 = byzanceParser->get ## ARG2(2);\
    ARG3 arg3 = byzanceParser->get ## ARG3(3);\
    ARG4 arg4 = byzanceParser->get ## ARG4(4);\
    ARG5 arg5 = byzanceParser->get ## ARG5(5);\
    ARG6 arg6 = byzanceParser->get ## ARG6(6);\
    METHOD\
    ARG1 ## Free(arg1);\
    ARG2 ## Free(arg2);\
    ARG3 ## Free(arg3);\
    ARG4 ## Free(arg4);\
    ARG5 ## Free(arg5);\
    ARG6 ## Free(arg6);\
}\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME );

#define BYZANCE_MESSAGE_IN_7A(NAME, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, METHOD)\
void message_input_ ## NAME (ByzanceParser* byzanceParser) {\
    ARG1 arg1 = byzanceParser->get ## ARG1(1);\
    ARG2 arg2 = byzanceParser->get ## ARG2(2);\
    ARG3 arg3 = byzanceParser->get ## ARG3(3);\
    ARG4 arg4 = byzanceParser->get ## ARG4(4);\
    ARG5 arg5 = byzanceParser->get ## ARG5(5);\
    ARG6 arg6 = byzanceParser->get ## ARG6(6);\
    ARG7 arg7 = byzanceParser->get ## ARG7(7);\
    METHOD\
    ARG1 ## Free(arg1);\
    ARG2 ## Free(arg2);\
    ARG3 ## Free(arg3);\
    ARG4 ## Free(arg4);\
    ARG5 ## Free(arg5);\
    ARG6 ## Free(arg6);\
    ARG7 ## Free(arg7);\
}\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME );

#define BYZANCE_MESSAGE_IN_8A(NAME, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, METHOD)\
void message_input_ ## NAME (ByzanceParser* byzanceParser) {\
    ARG1 arg1 = byzanceParser->get ## ARG1(1);\
    ARG2 arg2 = byzanceParser->get ## ARG2(2);\
    ARG3 arg3 = byzanceParser->get ## ARG3(3);\
    ARG4 arg4 = byzanceParser->get ## ARG4(4);\
    ARG5 arg5 = byzanceParser->get ## ARG5(5);\
    ARG6 arg6 = byzanceParser->get ## ARG6(6);\
    ARG7 arg7 = byzanceParser->get ## ARG7(7);\
    ARG8 arg8 = byzanceParser->get ## ARG8(8);\
    METHOD\
    ARG1 ## Free(arg1);\
    ARG2 ## Free(arg2);\
    ARG3 ## Free(arg3);\
    ARG4 ## Free(arg4);\
    ARG5 ## Free(arg5);\
    ARG6 ## Free(arg6);\
    ARG7 ## Free(arg7);\
    ARG8 ## Free(arg8);\
}\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME );

#define BYZANCE_MESSAGE_IN_ERROR(...)    _Pragma ("BYZANCE_MESSAGE_IN has 3-10 parameters (format is BYZANCE_MESSAGE_IN(NAME, ARG1_TYPE-ARG8_TYPE, METHOD))")
#define BYZANCE_MESSAGE_IN_ERROR_0A(...)    BYZANCE_MESSAGE_IN_ERROR()
#define BYZANCE_MESSAGE_IN_ERROR_00A(...)   BYZANCE_MESSAGE_IN_ERROR()

#define BYZANCE_GET_MESSAGE_IN_MACRO(_00,_0,_1,_2,_3,_4,_5,_6,_7,_8,NAME,...) NAME
#define BYZANCE_MESSAGE_IN(...) BYZANCE_GET_MESSAGE_IN_MACRO(__VA_ARGS__, BYZANCE_MESSAGE_IN_8A, BYZANCE_MESSAGE_IN_7A, BYZANCE_MESSAGE_IN_6A, BYZANCE_MESSAGE_IN_5A, BYZANCE_MESSAGE_IN_4A, BYZANCE_MESSAGE_IN_3A, BYZANCE_MESSAGE_IN_2A, BYZANCE_MESSAGE_IN_1A, BYZANCE_MESSAGE_IN_ERROR_0A, BYZANCE_MESSAGE_IN_ERROR_00A)(__VA_ARGS__)

// MESSAGE OUT

#define BYZANCE_MESSAGE_OUT_1A(NAME, ARG1)\
void NAME(ARG1 ## Const arg1) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
ByzanceCore::message_output_set_value( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_2A(NAME, ARG1, ARG2)\
void NAME(ARG1 ## Const arg1, ARG2 ## Const arg2) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
byzance_serializer_ ## NAME->add ## ARG2(arg2, 2);\
ByzanceCore::message_output_set_value( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_3A(NAME, ARG1, ARG2, ARG3)\
void NAME(ARG1 ## Const arg1, ARG2 ## Const arg2, ARG3 ## Const arg3) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
byzance_serializer_ ## NAME->add ## ARG2(arg2, 2);\
byzance_serializer_ ## NAME->add ## ARG3(arg3, 3);\
ByzanceCore::message_output_set_value( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_4A(NAME, ARG1, ARG2, ARG3, ARG4)\
void NAME(ARG1 ## Const arg1, ARG2 ## Const arg2, ARG3 ## Const arg3, ARG4 ## Const arg4) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
byzance_serializer_ ## NAME->add ## ARG2(arg2, 2);\
byzance_serializer_ ## NAME->add ## ARG3(arg3, 3);\
byzance_serializer_ ## NAME->add ## ARG4(arg4, 4);\
ByzanceCore::message_output_set_value( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_5A(NAME, ARG1, ARG2, ARG3, ARG4, ARG5)\
void NAME(ARG1 ## Const arg1, ARG2 ## Const arg2, ARG3 ## Const arg3, ARG4 ## Const arg4, ARG5 ## Const arg5) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
byzance_serializer_ ## NAME->add ## ARG2(arg2, 2);\
byzance_serializer_ ## NAME->add ## ARG3(arg3, 3);\
byzance_serializer_ ## NAME->add ## ARG4(arg4, 4);\
byzance_serializer_ ## NAME->add ## ARG5(arg5, 5);\
ByzanceCore::message_output_set_value( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_6A(NAME, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6)\
void NAME(ARG1 ## Const arg1, ARG2 ## Const arg2, ARG3 ## Const arg3, ARG4 ## Const arg4, ARG5 ## Const arg5, ARG6 ## Const arg6) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
byzance_serializer_ ## NAME->add ## ARG2(arg2, 2);\
byzance_serializer_ ## NAME->add ## ARG3(arg3, 3);\
byzance_serializer_ ## NAME->add ## ARG4(arg4, 4);\
byzance_serializer_ ## NAME->add ## ARG5(arg5, 5);\
byzance_serializer_ ## NAME->add ## ARG6(arg6, 6);\
ByzanceCore::message_output_set_value( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_7A(NAME, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7)\
void NAME(ARG1 ## Const arg1, ARG2 ## Const arg2, ARG3 ## Const arg3, ARG4 ## Const arg4, ARG5 ## Const arg5, ARG6 ## Const arg6, ARG7 ## Const arg7) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
byzance_serializer_ ## NAME->add ## ARG2(arg2, 2);\
byzance_serializer_ ## NAME->add ## ARG3(arg3, 3);\
byzance_serializer_ ## NAME->add ## ARG4(arg4, 4);\
byzance_serializer_ ## NAME->add ## ARG5(arg5, 5);\
byzance_serializer_ ## NAME->add ## ARG6(arg6, 6);\
byzance_serializer_ ## NAME->add ## ARG7(arg7, 7);\
ByzanceCore::message_output_set_value( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_8A(NAME, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8)\
void NAME(ARG1 ## Const arg1, ARG2 ## Const arg2, ARG3 ## Const arg3, ARG4 ## Const arg4, ARG5 ## Const arg5, ARG6 ## Const arg6, ARG7 ## Const arg7, ARG8 ## Const arg8) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
byzance_serializer_ ## NAME->add ## ARG2(arg2, 2);\
byzance_serializer_ ## NAME->add ## ARG3(arg3, 3);\
byzance_serializer_ ## NAME->add ## ARG4(arg4, 4);\
byzance_serializer_ ## NAME->add ## ARG5(arg5, 5);\
byzance_serializer_ ## NAME->add ## ARG6(arg6, 6);\
byzance_serializer_ ## NAME->add ## ARG7(arg7, 7);\
byzance_serializer_ ## NAME->add ## ARG8(arg8, 8);\
ByzanceCore::message_output_set_value( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_ERROR(...)   _Pragma ("BYZANCE_MESSAGE_OUT has 2-9 parameters (format is BYZANCE_MESSAGE_OUT(NAME, ARG1_TYPE-ARG8_TYPE))")
#define BYZANCE_MESSAGE_OUT_ERROR_0A(...)   BYZANCE_MESSAGE_OUT_ERROR()

#define BYZANCE_GET_MESSAGE_OUT_MACRO(_00,_1,_2,_3,_4,_5,_6,_7,_8,NAME,...) NAME
#define BYZANCE_MESSAGE_OUT(...) BYZANCE_GET_MESSAGE_OUT_MACRO(__VA_ARGS__, BYZANCE_MESSAGE_OUT_8A, BYZANCE_MESSAGE_OUT_7A, BYZANCE_MESSAGE_OUT_6A, BYZANCE_MESSAGE_OUT_5A, BYZANCE_MESSAGE_OUT_4A, BYZANCE_MESSAGE_OUT_3A, BYZANCE_MESSAGE_OUT_2A, BYZANCE_MESSAGE_OUT_1A, BYZANCE_MESSAGE_OUT_ERROR_00A)(__VA_ARGS__)

#endif
