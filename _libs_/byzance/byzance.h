#ifndef BYZANCE_H
#define BYZANCE_H

#include "mbed.h"
#include "rtos.h"

#include "extmem.h"
#include "extmem_config.h"

#include <vector>
#include <string>

PwmOut		ledSys(LED_SYS);
uint8_t 	sysLedSpeed = 5;

using namespace std;

#define BYZANCE_UNUSED_ARG(x) (void)(x)

#define MQTTCLIENT_QOS1 1
#define MQTTCLIENT_QOS2 0

#define MQTT_MAX_TOPIC_SIZE		128
#define MQTT_MAX_PAYLOAD_SIZE	256
#define MQTT_MAX_PACKET_SIZE 	MQTT_MAX_TOPIC_SIZE + MQTT_MAX_PAYLOAD_SIZE + 10

#define MQTT_MAX_MESSAGE_HANDLERS 10

#if !defined(BYZANCE_DEBUG)
    #define BYZANCE_DEBUG(...) {}
#endif

#if !defined(__BUILD_ID__)
    #define __BUILD_ID__ UNKNOWN_BUILD_ID
#endif

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

#define DEBUG BYZANCE_DEBUG
#define LOG BYZANCE_DEBUG
#define WARN BYZANCE_DEBUG
#define ERROR BYZANCE_DEBUG

typedef bool        ByzanceBool;
typedef int32_t     ByzanceInt;
typedef float       ByzanceFloat;
typedef char*       ByzanceString;

typedef const bool        ByzanceBoolConst;
typedef const int32_t     ByzanceIntConst;
typedef const float       ByzanceFloatConst;
typedef const char*       ByzanceStringConst;

#define ByzanceBoolFree(ARG) {}
#define ByzanceIntFree(ARG) {}
#define ByzanceFloatFree(ARG) {}
#define ByzanceStringFree(ARG) free(ARG)

typedef enum
{
	BYZANCE_OK						= 0x00,
	BYZANCE_IP_ERROR				= 0x01,
	BYZANCE_MQTT_CONNECTION_ERROR	= 0x02,
	BYZANCE_MQTT_SUBSCRIBE_ERROR	= 0x03,
	BYZANCE_SYNTAX_ERROR			= 0x04
} Byzance_Err_TypeDef;

#define BYZANCE_DIGITAL_IN(NAME, METHOD)\
void digital_input_ ## NAME (bool value) {\
    METHOD\
}\
ByzanceDigitalInputRegistration digital_input_ ## NAME ## _registration( #NAME, digital_input_ ## NAME );\

#define BYZANCE_DIGITAL_OUT(NAME)\
void NAME (bool arg) {\
    Byzance::digitalOutputSetValue( #NAME, arg );\
}

#define BYZANCE_ANALOG_IN(NAME, METHOD)\
void analog_input_ ## NAME (float value) {\
    METHOD\
}\
ByzanceAnalogInputRegistration analog_input_ ## NAME ## _registration( #NAME, analog_input_ ## NAME );\

#define BYZANCE_ANALOG_OUT(NAME)\
void NAME (float arg) {\
    Byzance::analogOutputSetValue( #NAME, arg );\
}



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



#define BYZANCE_MESSAGE_OUT_1A(NAME, ARG1)\
void NAME(ARG1 ## Const arg1) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
Byzance::messageOutputSetValue( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_2A(NAME, ARG1, ARG2)\
void NAME(ARG1 ## Const arg1, ARG2 ## Const arg2) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
byzance_serializer_ ## NAME->add ## ARG2(arg2, 2);\
Byzance::messageOutputSetValue( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_3A(NAME, ARG1, ARG2, ARG3)\
void NAME(ARG1 ## Const arg1, ARG2 ## Const arg2, ARG3 ## Const arg3) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
byzance_serializer_ ## NAME->add ## ARG2(arg2, 2);\
byzance_serializer_ ## NAME->add ## ARG3(arg3, 3);\
Byzance::messageOutputSetValue( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_4A(NAME, ARG1, ARG2, ARG3, ARG4)\
void NAME(ARG1 ## Const arg1, ARG2 ## Const arg2, ARG3 ## Const arg3, ARG4 ## Const arg4) {\
ByzanceSerializer* byzance_serializer_ ## NAME = new ByzanceSerializer();\
byzance_serializer_ ## NAME->add ## ARG1(arg1, 1);\
byzance_serializer_ ## NAME->add ## ARG2(arg2, 2);\
byzance_serializer_ ## NAME->add ## ARG3(arg3, 3);\
byzance_serializer_ ## NAME->add ## ARG4(arg4, 4);\
Byzance::messageOutputSetValue( #NAME, byzance_serializer_ ## NAME);\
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
Byzance::messageOutputSetValue( #NAME, byzance_serializer_ ## NAME);\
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
Byzance::messageOutputSetValue( #NAME, byzance_serializer_ ## NAME);\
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
Byzance::messageOutputSetValue( #NAME, byzance_serializer_ ## NAME);\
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
Byzance::messageOutputSetValue( #NAME, byzance_serializer_ ## NAME);\
delete byzance_serializer_ ## NAME;\
}

#define BYZANCE_MESSAGE_OUT_ERROR(...)   _Pragma ("BYZANCE_MESSAGE_OUT has 2-9 parameters (format is BYZANCE_MESSAGE_OUT(NAME, ARG1_TYPE-ARG8_TYPE))")
#define BYZANCE_MESSAGE_OUT_ERROR_0A(...)   BYZANCE_MESSAGE_OUT_ERROR()

#define BYZANCE_GET_MESSAGE_OUT_MACRO(_00,_1,_2,_3,_4,_5,_6,_7,_8,NAME,...) NAME
#define BYZANCE_MESSAGE_OUT(...) BYZANCE_GET_MESSAGE_OUT_MACRO(__VA_ARGS__, BYZANCE_MESSAGE_OUT_8A, BYZANCE_MESSAGE_OUT_7A, BYZANCE_MESSAGE_OUT_6A, BYZANCE_MESSAGE_OUT_5A, BYZANCE_MESSAGE_OUT_4A, BYZANCE_MESSAGE_OUT_3A, BYZANCE_MESSAGE_OUT_2A, BYZANCE_MESSAGE_OUT_1A, BYZANCE_MESSAGE_OUT_ERROR_00A)(__VA_ARGS__)

#include "MQTTEthernet.h"
#include "MQTTClient.h"

#define BYZANCE_PROTOCOL_VERSION_1      0x01

#define BYZANCE_PROTOCOL_NO_TYPE        0x00
#define BYZANCE_PROTOCOL_BOOL_TYPE      0x01
#define BYZANCE_PROTOCOL_INT_TYPE       0x02
#define BYZANCE_PROTOCOL_FLOAT_TYPE     0x03
#define BYZANCE_PROTOCOL_STRING_TYPE    0x04

#define BYZNACE_PROTOCOL_PACKET_MAX_LEN 256

class ByzanceParser {
public:
    ByzanceParser(char *value, int valueLen) {
        if (valueLen < 5 || valueLen > BYZNACE_PROTOCOL_PACKET_MAX_LEN) {
            BYZANCE_DEBUG("Invalid message protocol length.\n");
            _end = 1;
            return;
        }
        if (value[0] != BYZANCE_PROTOCOL_VERSION_1) {
            BYZANCE_DEBUG("Invalid message protocol version.\n");
            _end = 1;
            return;
        }

        _value = (char*)malloc(BYZNACE_PROTOCOL_PACKET_MAX_LEN + 1);
        memcpy(_value, value, valueLen);
        _value[256] = 0x00;

        _valueLen = valueLen;
        _pointer = 0;
        _end = 0;
        if (_valueLen < 5) {
            BYZANCE_DEBUG("Invalid message protocol length.\n");
            _end = 1;
            return;
        }
        if (_value[0] != BYZANCE_PROTOCOL_VERSION_1) {
            BYZANCE_DEBUG("Invalid message protocol version.\n");
            _end = 1;
            return;
        }

        _argTypes[0] = _value[1] >> 4;
        _argTypes[1] = _value[1] & 0x0F;
        _argTypes[2] = _value[2] >> 4;
        _argTypes[3] = _value[2] & 0x0F;
        _argTypes[4] = _value[3] >> 4;
        _argTypes[5] = _value[3] & 0x0F;
        _argTypes[6] = _value[4] >> 4;
        _argTypes[7] = _value[4] & 0x0F;

        _pointer = 5;

    }
    ~ByzanceParser() {
        free(_value);
    }
    ByzanceInt getByzanceInt(const char position) {
        ByzanceInt ret = 0;
        if (!_end) {
            if (_argTypes[position-1] != BYZANCE_PROTOCOL_INT_TYPE) {
                _end = 1;
                BYZANCE_DEBUG("Invalid type on arg%d (expected %02X got %02X).\n", position, BYZANCE_PROTOCOL_INT_TYPE, _argTypes[position-1]);
                return ret;
            }
            int retLen = sizeof(ret);
            if ((_pointer + retLen) <= _valueLen) {
                reverseCopy(&ret, (_value + _pointer), retLen);
                _pointer += retLen;
            } else {
                _end = 1;
            }
        }
        return ret;
    }
    ByzanceString getByzanceString(const char position) {
        ByzanceString ret = (ByzanceString)"";
        if (!_end) {
            if (_argTypes[position-1] != BYZANCE_PROTOCOL_STRING_TYPE) {
                _end = 1;
                BYZANCE_DEBUG("Invalid type on arg%d (expected %02X got %02X).\n", position, BYZANCE_PROTOCOL_STRING_TYPE, _argTypes[position-1]);
                return ret;
            }
            int strLen = (strlen(_value + _pointer)+1);
            if ((_pointer + strLen) <= _valueLen) {
                ret = (ByzanceString)malloc(strLen);
                strcpy(ret, (_value + _pointer));
                _pointer += strLen;
            } else {
                _end = 1;
            }
        }
        return ret;
    }
    ByzanceBool getByzanceBool(const char position) {
        ByzanceBool ret = 0;
        if (!_end) {
            if (_argTypes[position-1] != BYZANCE_PROTOCOL_BOOL_TYPE) {
                _end = 1;
                BYZANCE_DEBUG("Invalid type on arg%d (expected %02X got %02X).\n", position, BYZANCE_PROTOCOL_BOOL_TYPE, _argTypes[position-1]);
                return ret;
            }
            int retLen = sizeof(ret);
            if ((_pointer + retLen) <= _valueLen) {
                reverseCopy(&ret, (_value + _pointer), retLen);
                _pointer += retLen;
            } else {
                _end = 1;
            }
        }
        return ret;
    }
    ByzanceFloat getByzanceFloat(const char position) {
        ByzanceFloat ret = 0.0f;
        if (!_end) {
            if (_argTypes[position-1] != BYZANCE_PROTOCOL_FLOAT_TYPE) {
                _end = 1;
                BYZANCE_DEBUG("Invalid type on arg%d (expected %02X got %02X).\n", position, BYZANCE_PROTOCOL_FLOAT_TYPE, _argTypes[position-1]);
                return ret;
            }
            int retLen = sizeof(ret);
            if ((_pointer + retLen) <= _valueLen) {
                reverseCopy(&ret, (_value + _pointer), retLen);
                _pointer += retLen;
            } else {
                _end = 1;
            }
        }
        return ret;
    }

protected:
    char *_value;
    int _valueLen;
    int _pointer;
    bool _end;

    char _argTypes[8];

    void reverseCopy(void *dst, const void *src, size_t n)
    {
        size_t i;
        for (i=0; i < n; ++i)
            ((char*)dst)[n-1-i] = ((char*)src)[i];
    }
};

class ByzanceSerializer {
public:
    ByzanceSerializer() {
        _value = (char*)malloc(BYZNACE_PROTOCOL_PACKET_MAX_LEN);
        _value[0] = BYZANCE_PROTOCOL_VERSION_1;
        _value[1] = BYZANCE_PROTOCOL_NO_TYPE;
        _value[2] = BYZANCE_PROTOCOL_NO_TYPE;
        _value[3] = BYZANCE_PROTOCOL_NO_TYPE;
        _value[4] = BYZANCE_PROTOCOL_NO_TYPE;
        _pointer = 5;
    }
    ~ByzanceSerializer() {
        free(_value);
    }
    bool addByzanceInt(ByzanceInt value, const char position) {
        int valueLen = sizeof(value);
        writeType(position, BYZANCE_PROTOCOL_INT_TYPE);
        if ((_pointer + valueLen) <= BYZNACE_PROTOCOL_PACKET_MAX_LEN) {
            reverseCopy((_value + _pointer), &value, valueLen);
            _pointer += valueLen;
            return 1;
        } else {
            return 0;
        }
    }
    bool addByzanceBool(ByzanceBool value, const char position) {
        int valueLen = sizeof(value);
        writeType(position, BYZANCE_PROTOCOL_BOOL_TYPE);
        if ((_pointer + valueLen) <= BYZNACE_PROTOCOL_PACKET_MAX_LEN) {
            reverseCopy((_value + _pointer), &value, valueLen);
            _pointer += valueLen;
            return 1;
        } else {
            return 0;
        }
    }
    bool addByzanceFloat(ByzanceFloat value, const char position) {
        int valueLen = sizeof(value);
        writeType(position, BYZANCE_PROTOCOL_FLOAT_TYPE);
        if ((_pointer + valueLen) <= BYZNACE_PROTOCOL_PACKET_MAX_LEN) {
            reverseCopy((_value + _pointer), &value, valueLen);
            _pointer += valueLen;
            return 1;
        } else {
            return 0;
        }
    }
    bool addByzanceString(ByzanceStringConst value, const char position) {
        int valueLen = strlen(value) + 1;
        writeType(position, BYZANCE_PROTOCOL_STRING_TYPE);
        if ((_pointer + valueLen) <= BYZNACE_PROTOCOL_PACKET_MAX_LEN) {
            strcpy((_value + _pointer), value);
            _pointer += valueLen;
            return 1;
        } else {
            return 0;
        }
    }
    bool addByzanceString(ByzanceString value, const char position) {
        int valueLen = strlen(value) + 1;
        writeType(position, BYZANCE_PROTOCOL_STRING_TYPE);
        if ((_pointer + valueLen) <= BYZNACE_PROTOCOL_PACKET_MAX_LEN) {
            strcpy((_value + _pointer), value);
            _pointer += valueLen;
            return 1;
        } else {
            return 0;
        }
    }
    char* getValue() {
        return _value;
    }
    int getValueLen() {
        return _pointer;
    }
protected:
    char *_value;
    int _pointer;

    void reverseCopy(void *dst, const void *src, size_t n)
    {
        size_t i;
        for (i=0; i < n; ++i)
            ((char*)dst)[n-1-i] = ((char*)src)[i];
    }

    void writeType(const char position, const char type) {
        int pos = 1+((position-1)/2);
        if (position % 2) {
            _value[pos] |= (type << 4) & 0xF0;
        } else {
            _value[pos] |= type & 0x0F;
        }
    }
};


class ByzanceDigitalInputRegistration {
public:
    ByzanceDigitalInputRegistration(const char* number, void (*fptr)(bool));
    const char* getName();
    void call(bool value);
    bool getLastValue();
protected:
    const char* _name;
    bool _lastValue = false;
    FunctionPointerArg1<void, bool> _function;
};

class ByzanceAnalogInputRegistration {
public:
    ByzanceAnalogInputRegistration(const char* number, void (*fptr)(float));
    const char* getName();
    void call(float value);
    float getLastValue();
protected:
    const char* _name;
    float _lastValue = 0.0f;
    FunctionPointerArg1<void, float> _function;
};

class ByzanceMessageInputRegistration {
public:
    ByzanceMessageInputRegistration(const char* name, void (*fptr)(ByzanceParser*));
    const char* getName();
    void call(ByzanceParser* value);
protected:
    const char* _name;
    FunctionPointerArg1<void, ByzanceParser*> _function;
};

class Byzance {

public:

	static Byzance_Err_TypeDef connect();

    static void addDigitalInputRegistration(ByzanceDigitalInputRegistration *registration);
    static void digitalOutputSetValue(const char *name, bool value);

    static void addAnalogInputRegistration(ByzanceAnalogInputRegistration *registration);
    static void analogOutputSetValue(const char *name, float value);

    static void addMessageInputRegistration(ByzanceMessageInputRegistration *registration);
    static void messageOutputSetValue(const char *name, ByzanceSerializer* serializer);
protected:

    static int getSubtopic(string topic, char* subtopic, uint8_t level);
    static vector<int> findLocation(string sample, char c);

    static void mqttSendState();
    static void mqttSendInitState();

    static void mqttThread(void const *args);
    static void httpThread(void const *args);
    static void ledSysThread(void const *args);

    static void mqttDigitalInputsMessageArrived(MQTT::MessageData& md);
    static void mqttAnalogInputsMessageArrived(MQTT::MessageData& md);
    static void mqttMessageInputsMessageArrived(MQTT::MessageData& md);

    /*
    static void mqttFirmwareCommandsArrived(MQTT::MessageData& md);
    static void mqttFirmwareDataArrived(MQTT::MessageData& md);
    */

    static void mqttCommandsArrived(MQTT::MessageData& md);
    static void mqttConfigArrived(MQTT::MessageData& md);

    static vector<ByzanceDigitalInputRegistration>                                                  *_digitalInputs;
    static vector<ByzanceAnalogInputRegistration>                                                   *_analogInputs;
    static vector<ByzanceMessageInputRegistration>                                                  *_messageInputs;
    static MQTTEthernet                                                                             *_ipstack;
    static MQTT::Client<MQTTEthernet, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>   *_client; 
    static Thread                                                                                   *_mqttThread;
    static Thread                                                                                   *_httpThread;
    static Thread                                                                                   *_ledSysThread;
    static char   	                                                                                 *_macAddress;

    static ExtMem	                                                     *_extmem;

private:
    Byzance() {};
    ~Byzance() {};
};

// static definitions
vector<ByzanceDigitalInputRegistration>                                                     *Byzance::_digitalInputs = new vector<ByzanceDigitalInputRegistration>;
vector<ByzanceAnalogInputRegistration>                                                      *Byzance::_analogInputs = new vector<ByzanceAnalogInputRegistration>;
vector<ByzanceMessageInputRegistration>                                                     *Byzance::_messageInputs = new vector<ByzanceMessageInputRegistration>;
MQTTEthernet                                                                                *Byzance::_ipstack;
MQTT::Client<MQTTEthernet, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>      *Byzance::_client;
Thread                                                                                      *Byzance::_mqttThread;
Thread                                                                                      *Byzance::_httpThread;
Thread                                                                                      *Byzance::_ledSysThread;
char                                                                                        *Byzance::_macAddress;

ExtMem	                                                        *Byzance::_extmem;

// BEGIN class Byzance 
// public:
Byzance_Err_TypeDef Byzance::connect() {

	Byzance::_ledSysThread = new Thread(&Byzance::ledSysThread, NULL, osPriorityLow, 1024);

    BYZANCE_DEBUG("Byzance init\n");

    #if defined(TARGET_BYZANCE_YODAG2) || defined(TARGET_BYZANCE_YODAG2_BOOTLOADER) 
        // TODO: only fix for crystal on YodaG2
        HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_HSE, RCC_MCODIV_1);
    #endif

    #ifdef TARGET_BYZANCE_YODAG2

		external_spiflash spi_settings;

		spi_settings.speed	 		= 84000000;
		spi_settings.manID	 		= 0x20;
		spi_settings.memType		= 0xBA;
		spi_settings.memCap 		= 0x17;
		spi_settings.size 			= SPIFLASH_SIZE;
		spi_settings.sectors 		= SPIFLASH_SECTORS;
		spi_settings.sector_size 	= SPIFLASH_SECTOR_SIZE;
		spi_settings.subsectors 	= SPIFLASH_SUBSECTORS;
		spi_settings.subsector_size = SPIFLASH_SUBSECTOR_SIZE;
		spi_settings.pages 			= SPIFLASH_PAGES;
		spi_settings.page_size 		= SPIFLASH_PAGE_SIZE;
		spi_settings.otp_bytes 		= SPIFLASH_OTP_BYTES;
		spi_settings.spi_mosi		= PC_3;
		spi_settings.spi_miso		= PC_2;
		spi_settings.spi_sck		= PB_10;
		spi_settings.spi_csn		= PD_7;

        Byzance::_extmem = new ExtMem(spi_settings);

        //Byzance::_extflash->get_jedec_id(&manID, &memType, &memCap);

        //BYZANCE_DEBUG("manID = %02X, memType = %02X, memCap = %02X\n", manID, memType, memCap);
    #endif

    Byzance::_ipstack = new MQTTEthernet();
    Byzance::_macAddress = Byzance::_ipstack->getEth().getMACAddress();

    BYZANCE_DEBUG("IP Address is %s\n", Byzance::_ipstack->getEth().getIPAddress());
    BYZANCE_DEBUG("MAC Address is %s\n", Byzance::_macAddress);

    Byzance::_client = new MQTT::Client<MQTTEthernet, Countdown, MQTT_MAX_PACKET_SIZE, MQTT_MAX_MESSAGE_HANDLERS>(*Byzance::_ipstack);
    
    //192.168.65.237:1881 // Tom
    //192.168.65.30:1881 // David
	//192.168.65.179:1881 // Martin

    char hostname[32];
    int port;

    char mqttIP[4];
    int mqttPort;

    _extmem->read_data(PART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_IP, mqttIP, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_IP);
    _extmem->read_data(PART_CONFIG, EXTMEM_OFFSET_MQTT_NORMAL_BROKER_PORT, &mqttPort, EXTMEM_SIZEOF_MQTT_NORMAL_BROKER_PORT);

    //pc.printf("Connecting to %d.%d.%d.%d:%d\n", mqttIP[0], mqttIP[1], mqttIP[2], mqttIP[3], mqttPort);
    sprintf(hostname, "%d.%d.%d.%d", mqttIP[0], mqttIP[1], mqttIP[2], mqttIP[3]);

    port = mqttPort;

    // Socket connect
    BYZANCE_DEBUG("Connecting to %s:%d\n", hostname, port);
    int rc = Byzance::_ipstack->connect(const_cast<char*>(hostname), port);
    if (rc != 0){
    	//_ipstack->
        BYZANCE_DEBUG("rc from TCP connect is %d\n", rc);
    	return BYZANCE_IP_ERROR;
    }

    static char clientId[MQTT_MAX_TOPIC_SIZE];
    snprintf(clientId, sizeof(clientId), "yoda_%s", Byzance::_macAddress);

    // MQTT Connect
    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;       
    data.MQTTVersion = 3;
    data.clientID.cstring = (char *)clientId;
    data.username.cstring = (char *)"user"; //TODO: some login
    data.password.cstring = (char *)"pass"; //TODO: some login
    if ((rc = Byzance::_client->connect(data)) != 0){
        BYZANCE_DEBUG("rc from MQTT connect is %d\n", rc);
        return BYZANCE_MQTT_CONNECTION_ERROR;
    }
    
    BYZANCE_DEBUG("MQTT connected\n");

    // Subscribe to digital in
    static char digitalInTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(digitalInTopic, sizeof(digitalInTopic), "yoda_%s/digital_in/+", Byzance::_macAddress);
    BYZANCE_DEBUG("Going subscribe topic %s\n", digitalInTopic);
    if ((rc = Byzance::_client->subscribe(digitalInTopic, MQTT::QOS1, &Byzance::mqttDigitalInputsMessageArrived)) != 0){
        BYZANCE_DEBUG("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    // Subscribe to analog in
    static char analogInTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(analogInTopic, sizeof(analogInTopic), "yoda_%s/analog_in/+", Byzance::_macAddress);
    BYZANCE_DEBUG("Going subscribe topic %s\n", analogInTopic);
    if ((rc = Byzance::_client->subscribe(analogInTopic, MQTT::QOS1, &Byzance::mqttAnalogInputsMessageArrived)) != 0){
        BYZANCE_DEBUG("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    // Subscribe to message in
    static char messageInTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(messageInTopic, sizeof(messageInTopic), "yoda_%s/message_in/+", Byzance::_macAddress);
    BYZANCE_DEBUG("Going subscribe topic %s\n", messageInTopic);
    if ((rc = Byzance::_client->subscribe(messageInTopic, MQTT::QOS1, &Byzance::mqttMessageInputsMessageArrived)) != 0){
        BYZANCE_DEBUG("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    /*
     * Používají se topicy command_in a command_out.
     * Pokud do nějakého topicu něco pošlu a jsem do něho subscribovaný, tak mi to dojde zpátky.
     * To úplně nechci, proto se subscribuju jenom do topicu command_in (z pohledu yody)
     * a topic command_out nesubscribuju a v příslušném místě tam jenom nasypu odpověď.
     */

    // Subscribe to command in
    static char commandsTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(commandsTopic, sizeof(commandsTopic), "yoda_%s/command_in/#", Byzance::_macAddress);
    BYZANCE_DEBUG("Going subscribe topic %s\n", commandsTopic);
    if ((rc = Byzance::_client->subscribe(commandsTopic, MQTT::QOS1, &Byzance::mqttCommandsArrived)) != 0){
        BYZANCE_DEBUG("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    /*
     * Konfigurace YODY je odebíraná topicem config_in
     */
    static char configTopic[MQTT_MAX_TOPIC_SIZE];
    snprintf(configTopic, sizeof(configTopic), "yoda_%s/config_in/#", Byzance::_macAddress);
    BYZANCE_DEBUG("Going subscribe topic %s\n", commandsTopic);
    if ((rc = Byzance::_client->subscribe(configTopic, MQTT::QOS1, &Byzance::mqttConfigArrived)) != 0){
        BYZANCE_DEBUG("rc from MQTT subscribe is %d\n", rc);
        return BYZANCE_MQTT_SUBSCRIBE_ERROR;
    }

    Byzance::mqttSendInitState();

    // Start thread
    Byzance::_mqttThread = new Thread(&Byzance::mqttThread, NULL, osPriorityLow, 4096);
    Byzance::_httpThread = new Thread(&Byzance::httpThread, NULL, osPriorityLow, 4096);

    sysLedSpeed = 1;

    return BYZANCE_OK;
}

void Byzance::mqttSendState() {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/command_out/state", Byzance::_macAddress);
    char payload[256];
    snprintf(payload, sizeof(payload), "BUILD_ID=%s\n", TOSTRING(__BUILD_ID__));
    BYZANCE_DEBUG("Send message with payload=%s to topic=%s\n", payload, topicName);
    Byzance::_client->publish(topicName, payload, strlen(payload), MQTT::QOS1);
}

void Byzance::mqttSendInitState() {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/command_out/init_state", Byzance::_macAddress);
    char payload[256];
    snprintf(payload, sizeof(payload), "BUILD_ID=%s\n", TOSTRING(__BUILD_ID__));
    BYZANCE_DEBUG("Send message with payload=%s to topic=%s\n", payload, topicName);
    Byzance::_client->publish(topicName, payload, strlen(payload), MQTT::QOS1);
}

void Byzance::addDigitalInputRegistration(ByzanceDigitalInputRegistration *registration) {
    Byzance::_digitalInputs->push_back(*registration);
}

void Byzance::digitalOutputSetValue(const char *name, bool value) {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/digital_out/%s", Byzance::_macAddress, name);
    BYZANCE_DEBUG("Send message with payload=%d to topic=%s\n", value, topicName);
    Byzance::_client->publish(topicName, (void*)(value?"1":"0"), 1, MQTT::QOS1);
}

void Byzance::addAnalogInputRegistration(ByzanceAnalogInputRegistration *registration) {
    Byzance::_analogInputs->push_back(*registration);
}

void Byzance::analogOutputSetValue(const char *name, float value) {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/analog_out/%s", Byzance::_macAddress, name);
    char val[MQTT_MAX_TOPIC_SIZE];
    snprintf(val, sizeof(val), "%f", value);
    BYZANCE_DEBUG("Send message with payload=%d to topic=%s\n", val, topicName);
    Byzance::_client->publish(topicName, val, strlen(val), MQTT::QOS1);
}

void Byzance::addMessageInputRegistration(ByzanceMessageInputRegistration *registration) {
    Byzance::_messageInputs->push_back(*registration);
}

void Byzance::messageOutputSetValue(const char *name, ByzanceSerializer* serializer) {
    char topicName[MQTT_MAX_TOPIC_SIZE];
    snprintf(topicName, sizeof(topicName), "yoda_%s/message_out/%s", Byzance::_macAddress, name);
    char* payload = serializer->getValue();
    BYZANCE_DEBUG("Send message with payloadlen=%d to topic=%s\nPayload=", serializer->getValueLen(), topicName);
    for (int i = 0; i < serializer->getValueLen(); i++) {
        BYZANCE_DEBUG("%02X ", payload[i]);
    }
    BYZANCE_DEBUG("\n");
    Byzance::_client->publish(topicName, payload, serializer->getValueLen(), MQTT::QOS1);
}

// protected:
void Byzance::mqttThread(void const *args) {
    BYZANCE_UNUSED_ARG(args);
    while(true) {
        BYZANCE_DEBUG("_ipstack->isConnected=%d\n", Byzance::_ipstack->isConnected());

        if (Byzance::_client->isConnected()) {
            BYZANCE_DEBUG("_client->isConnected=1\n");

            int rc = 0;
            rc = Byzance::_client->yield(5000);
            BYZANCE_DEBUG("Yield state: %d\n", rc);

        } else {

        	BYZANCE_DEBUG("_client->isConnected=0\n");
        	Thread::wait(5000);
        }
    }
}

// protected:
void Byzance::ledSysThread(void const *args) {
    BYZANCE_UNUSED_ARG(args);
	ledSys.period(0.005f);
	while(true) {
		for(float p = 0.0f; p < 1.0f; p += 0.05f) {
			ledSys = p;
			Thread::wait(sysLedSpeed*10);
		}
		for(float p = 1.0f; p > 0.0f; p -= 0.05f) {
			ledSys = p;
			Thread::wait(sysLedSpeed*10);
		}
	}
}

void Byzance::httpThread(void const *args) {
    BYZANCE_UNUSED_ARG(args);
    //listening for http GET request

    BYZANCE_DEBUG("Going make HTTP server\n");

    TCPSocketServer svr;
    TCPSocketConnection client;

    bool serverIsListened = false;
    bool clientIsConnected = false;

    if(svr.bind(80)< 0) {
        BYZANCE_DEBUG("tcp server bind failed.\n");
        return;
    } else {
        BYZANCE_DEBUG("tcp server bind successed.\n");
        serverIsListened = true;
    }

    if(svr.listen(10) < 0) {
        BYZANCE_DEBUG("tcp server listen failed.\n");
        return;
    } else {
        BYZANCE_DEBUG("tcp server is listening...\n");
    }

    while (serverIsListened) {
        //blocking mode(never timeout)
        if(svr.accept(client)<0) {
            BYZANCE_DEBUG("failed to accept connection.\n");
        } else {
            BYZANCE_DEBUG("connection success!\nIP: %s\n",client.get_address());
            clientIsConnected = true;
            
            while(clientIsConnected) {
                char buffer[1024] = {};
                switch(client.receive(buffer, 1023)) {
                    case 0:
                        BYZANCE_DEBUG("recieved buffer is empty.\n");
                        clientIsConnected = false;
                        break;
                    case -1:
                        BYZANCE_DEBUG("failed to read data from client.\n");
                        clientIsConnected = false;
                        break;
                    default:
                        BYZANCE_DEBUG("Recieved Data: %d\n\n%.*s\n",strlen(buffer),strlen(buffer),buffer);
                        if(buffer[0] == 'G' && buffer[1] == 'E' && buffer[2] == 'T' ) {
                            BYZANCE_DEBUG("GET request incomming.\n");
                            if (buffer[3] == ' ' && buffer[4] == '/' && buffer[5] == 'b' && buffer[6] == 't' && buffer[7] == 'n' && buffer[8] == '1') {
                                char *responseHtml = (char *)"Button triggered.";
                                char echoHeader[256] = {};
                                sprintf(echoHeader,"HTTP/1.1 303 See Other\n\rLocation: /\n\rContent-Length: %d\n\rContent-Type: text\n\rConnection: Close\n\r\n\r",strlen(responseHtml));
                                client.send(echoHeader,strlen(echoHeader));
                                client.send(responseHtml,strlen(responseHtml));
                                clientIsConnected = false;
                                BYZANCE_DEBUG("btn1 done.\n");
                                Byzance::digitalOutputSetValue("10", true);
                                Byzance::digitalOutputSetValue("10", false);
                            } else {
                                //setup http response header & data
                                char responseHtml[2048] = {};
                                sprintf(responseHtml,
                                    "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Byznce Yoda G2</title></head>"
                                    "<body style=\"background-color: #159ab5; color: white; text-align: center; font-family: sans-serif; text-shadow: 0px 0px 7px #222;\">"
                                    "<h1 style=\"text-align: center; font-family: sans-serif;\">Byzance Yoda G2</h1>"
                                    "<a href=\"/btn1\" style=\"display: inline-block; width: 200px; height: 40px; background-color: seagreen; box-shadow: 0 0 10px #111; color: white; text-decoration: none; font-family: sans-serif; line-height: 40px; font-size: 22px;\">Klikni!</a>"
                                    "<br>"
                                    "<h2>Registred inputs:</h2>"
                                    "<table style=\"display:inline-block;\">");
                                for(unsigned int i=0; i<Byzance::_digitalInputs->size(); ++i) {
                                    sprintf(responseHtml + strlen(responseHtml),
                                        "<tr><td style=\"text-align: right;\">Digital input %s =</td><td>%s</td></tr>",
                                        (*Byzance::_digitalInputs)[i].getName(),
                                        (*Byzance::_digitalInputs)[i].getLastValue()?"<span style=\"color:lime;\">true</span>":"<span style=\"color:red;\">false</span>"
                                    );
                                }
                                for(unsigned int i=0; i<Byzance::_analogInputs->size(); ++i) {
                                    sprintf(responseHtml + strlen(responseHtml),
                                        "<tr><td style=\"text-align: right;\">Analog input %s =</td><td><span style=\"color:pink;\">%f</span></td></tr>",
                                        (*Byzance::_analogInputs)[i].getName(),
                                        (*Byzance::_analogInputs)[i].getLastValue()
                                    );
                                }
                                sprintf(responseHtml + strlen(responseHtml),
                                    "</table>"
                                    "<h2>Request:</h2>"
                                    "<pre style=\"border: 1px solid black; background-color: #222; color: silver; display: inline-block; width: 50%%; overflow: scroll; text-align: left; padding: 10px; box-shadow: 0 0 10px #111;\">%s</pre>"
                                    "</body></html>",
                                    buffer);
                                char echoHeader[256] = {};
                                sprintf(echoHeader,"HTTP/1.1 200 OK\n\rContent-Length: %d\n\rContent-Type: text\n\rConnection: Close\n\r\n\r",strlen(responseHtml));
                                client.send(echoHeader,strlen(echoHeader));
                                client.send(responseHtml,strlen(responseHtml));
                                clientIsConnected = false;
                                BYZANCE_DEBUG("echo back done.\n");
                            }
                        }
                        break;
                }
            }
            BYZANCE_DEBUG("close connection.\ntcp server is listening...\n");
            client.close();
        }
    }
}

void Byzance::mqttDigitalInputsMessageArrived(MQTT::MessageData& md) {
    MQTT::Message &message = md.message;
    BYZANCE_DEBUG("Message arrived: qos %d, retained %d, dup %d, packetid %d\n", message.qos, message.retained, message.dup, message.id);
    BYZANCE_DEBUG("Topic %.*s\n", md.topicName.lenstring.len, (char*) md.topicName.lenstring.data);
    BYZANCE_DEBUG("Payload %.*s\n", message.payloadlen, (char*)message.payload);

    string topicName((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);

    string name = topicName.substr(topicName.rfind("/") + 1);

    BYZANCE_DEBUG("name=%s\n", name.c_str());

    char firstPayloadChar = ((char*)message.payload)[0];
    BYZANCE_DEBUG("firstPayloadChar=%c\n", firstPayloadChar);

    bool val = !(firstPayloadChar == '0' || firstPayloadChar == 'f' || firstPayloadChar == 'F');

    for(unsigned int i=0; i<Byzance::_digitalInputs->size(); ++i) {
        if (strcmp((*Byzance::_digitalInputs)[i].getName(), name.c_str()) == 0) {
            (*Byzance::_digitalInputs)[i].call(val);
        }
    }
}

void Byzance::mqttAnalogInputsMessageArrived(MQTT::MessageData& md) {
    MQTT::Message &message = md.message;
    BYZANCE_DEBUG("Message arrived: qos %d, retained %d, dup %d, packetid %d\n", message.qos, message.retained, message.dup, message.id);
    BYZANCE_DEBUG("Topic %.*s\n", md.topicName.lenstring.len, (char*) md.topicName.lenstring.data);
    BYZANCE_DEBUG("Payload %.*s\n", message.payloadlen, (char*)message.payload);

    string topicName((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);

    string name = topicName.substr(topicName.rfind("/") + 1);

    BYZANCE_DEBUG("name=%s\n", name.c_str());

    char value[MQTT_MAX_TOPIC_SIZE];
    strncpy(value, (char*)message.payload, message.payloadlen);
    value[message.payloadlen] = '\0';

    float val = atof(value);

    BYZANCE_DEBUG("val=%f\n", val);

    for(unsigned int i=0; i<Byzance::_analogInputs->size(); ++i) {
        if (strcmp((*Byzance::_analogInputs)[i].getName(), name.c_str()) == 0) {
            (*Byzance::_analogInputs)[i].call(val);
        }
    }
}

void Byzance::mqttMessageInputsMessageArrived(MQTT::MessageData& md) {
    MQTT::Message &message = md.message;
    BYZANCE_DEBUG("Message arrived: qos %d, retained %d, dup %d, packetid %d\n", message.qos, message.retained, message.dup, message.id);
    BYZANCE_DEBUG("Topic %.*s\n", md.topicName.lenstring.len, (char*) md.topicName.lenstring.data);
    BYZANCE_DEBUG("Payload %.*s\n", message.payloadlen, (char*)message.payload);

    string topicName((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);

    string name = topicName.substr(topicName.rfind("/") + 1);

    BYZANCE_DEBUG("name=%s\n", name.c_str());

    for(unsigned int i=0; i<Byzance::_messageInputs->size(); ++i) {
        if (strcmp((*Byzance::_messageInputs)[i].getName(), name.c_str()) == 0) {
            ByzanceParser* bp = new ByzanceParser((char*)message.payload, message.payloadlen);
            (*Byzance::_messageInputs)[i].call(bp);
            delete bp;
        }
    }
}

/*
 * return 0 = OK
 * cokoliv jiného = error
 */

int Byzance::getSubtopic(string topic, char* subtopic, uint8_t level){

	int start = 0;
	int len = 0;

	// naplní do vektoru pozice lomítka
    vector<int> results = findLocation(topic,'/');

    // pokud není dostatek lomítek, vyhodí chybu
    if(results.size()<level) return 1;

    // pokud chci vytáhnout první level, vytahuju subtopic od 0 do prvního lomítka
    if(level==0){
    	start = 0;
    	len = results.at(0);
    }

    // pokud chci vytáhnout poslední level, vytahuju subtopic od posledního lomítka do konce
    else if (level==results.size()){
    	start = results.at(level-1) + 1;
    	len = topic.length() - results.at(level-1) - 1;
    } else {
    	start = results.at(level-1) + 1;
    	len = results.at(level) - results.at(level-1) - 1;
    }

    string pomocny = topic.substr(start, len);
    strcpy(subtopic, pomocny.c_str());

	return 0;
}


/*
 * najde všechny pozice konkrétního znaku a uloží do vektoru
 */
vector<int> Byzance::findLocation(string sample, char c)
{
	vector<int> characterLocations;
    for(uint32_t i =0; i < sample.size(); i++)
        if(sample[i] == c)
        	characterLocations.push_back(i);

    return characterLocations;
}

void Byzance::mqttCommandsArrived(MQTT::MessageData& md) {

	MQTT::Message &message = md.message;
	string topicName((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);
	//BYZANCE_DEBUG("Incoming topic:%s\n", topicName.c_str());

    char responseTopicName[MQTT_MAX_TOPIC_SIZE];
	char payload[MQTT_MAX_PAYLOAD_SIZE];
	sprintf(payload, "ok"); // payload odpovědi je zatím defaultně OK

	char subtopic2[MQTT_MAX_TOPIC_SIZE];
	char subtopic3[MQTT_MAX_TOPIC_SIZE];

	int i = 0;
	int res = 0;

    uint32_t flag = 0;

	// načte druhý a třetí level topicu do proměnné
	res = Byzance::getSubtopic(topicName, subtopic2, 2);
	res = Byzance::getSubtopic(topicName, subtopic3, 3);

	//BYZANCE_DEBUG("sub2 = %s\n", subtopic2);
	//BYZANCE_DEBUG("sub3 = %s\n", subtopic3);

	//string command = topicName.substr(topicName.rfind("/") + 1);

    //BYZANCE_DEBUG("command=%s ", command.c_str());
    //BYZANCE_DEBUG("data=%.*s\n", message.payloadlen, (char*)message.payload);

    if (strcmp("state", subtopic2) == 0) {

        Byzance::mqttSendState();

    } else if (strcmp("restart", subtopic2) == 0){

    	BYZANCE_DEBUG("Restarting\n");
    	wait_ms(200);
    	HAL_NVIC_SystemReset();


    } else if(strcmp("upload_start", subtopic3) == 0){

		string sizeString((char*) message.payload, message.payloadlen);
		uint32_t size = atoi(sizeString.c_str());

		if(strcmp("main_firmware", subtopic2) == 0){
			// zapíše flashFlag = 0;
			Byzance::_extmem->write_data(PART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, (char*)&flag, EXTMEM_SIZEOF_FLASHFLAG);

			// zapíše size
			Byzance::_extmem->write_data(PART_CONFIG, EXTMEM_OFFSET_MAIN_FIRMWARE_SIZE, (char*)&size, EXTMEM_SIZEOF_MAIN_FIRMWARE_SIZE);

			// promaže paměť
			uint32_t subsectorBegin = 0;
			subsectorBegin = Byzance::_extmem->calculate_subsector_index(PART_MAIN_FIRMWARE);
			uint32_t subsectorCnt = Byzance::_extmem->calculate_subsector_index(PART_MAIN_FIRMWARE+size) - Byzance::_extmem->calculate_subsector_index(PART_MAIN_FIRMWARE) + 1;
			BYZANCE_DEBUG("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsectorCnt, subsectorBegin);
			Byzance::_extmem->erase_subsectors(subsectorBegin, subsectorCnt);
			BYZANCE_DEBUG("smazano= %d\n", size);

			// potvrdí start update
			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/main_firmware/upload_start", Byzance::_macAddress);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

		} else if (strcmp("device_firmware", subtopic2) == 0){

			// nezapisuju flash flag

			// zapíše size
			Byzance::_extmem->write_data(PART_CONFIG, EXTMEM_OFFSET_DEVICE_FIRMWARE_SIZE, (char*)&size, EXTMEM_SIZEOF_DEVICE_FIRMWARE_SIZE);

			// promaže paměť
			uint32_t subsectorBegin = 0;
			subsectorBegin = Byzance::_extmem->calculate_subsector_index(PART_DEVICE_FIRMWARE);
			uint32_t subsectorCnt = Byzance::_extmem->calculate_subsector_index(PART_DEVICE_FIRMWARE+size) - Byzance::_extmem->calculate_subsector_index(PART_DEVICE_FIRMWARE) + 1;
			BYZANCE_DEBUG("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsectorCnt, subsectorBegin);
			Byzance::_extmem->erase_subsectors(subsectorBegin, subsectorCnt);
			BYZANCE_DEBUG("smazano= %d\n", size);

			// potvrdí start update
			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/device_firmware/upload_start", Byzance::_macAddress);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

		} else if (strcmp("backup_firmware", subtopic2) == 0){

			// nezapisuju flash flag

			// zapíše size
			Byzance::_extmem->write_data(PART_CONFIG, EXTMEM_OFFSET_BACKUP_FIRMWARE_SIZE, (char*)&size, EXTMEM_SIZEOF_BACKUP_FIRMWARE_SIZE);

			// promaže paměť
			uint32_t subsectorBegin = 0;
			subsectorBegin = Byzance::_extmem->calculate_subsector_index(PART_BACKUP_FIRMWARE);
			uint32_t subsectorCnt = Byzance::_extmem->calculate_subsector_index(PART_BACKUP_FIRMWARE+size) - Byzance::_extmem->calculate_subsector_index(PART_DEVICE_FIRMWARE) + 1;
			BYZANCE_DEBUG("mazeme=0x%08X sektoru od sektoru s cislem 0x%08X\n", subsectorCnt, subsectorBegin);
			Byzance::_extmem->erase_subsectors(subsectorBegin, subsectorCnt);
			BYZANCE_DEBUG("smazano= %d\n", size);

			// potvrdí start update
			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/backup_firmware/upload_start", Byzance::_macAddress);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

		} else if (strcmp("bootloader", subtopic2) == 0){

			// u bootloaderu se nemaže externí paměť, ale interní
			// zatím se tu nic nestane, jenom to napíše odpověď

			// potvrdí start update
			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/bootloader/upload_start", Byzance::_macAddress);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

		}

	} else if (strcmp("upload_end", subtopic3) == 0) {

		if (strcmp("main_firmware", subtopic2) == 0){
			// přepne flashFlag na 1
			flag = 1;
			Byzance::_extmem->write_data(PART_CONFIG, EXTMEM_OFFSET_FLASHFLAG, (char*)&flag, EXTMEM_SIZEOF_FLASHFLAG, true);

			// potvrdí end update
			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/main_firmware/upload_end", Byzance::_macAddress);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

		} else if (strcmp("device_firmware", subtopic2) == 0){

			// potvrdí end update
			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/device_firmware/upload_end", Byzance::_macAddress);
			sprintf(payload, "ok");
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

		} else if (strcmp("backup_firmware", subtopic2) == 0){

			// potvrdí end update
			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/backup_firmware/upload_end", Byzance::_macAddress);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

		} else if (strcmp("bootloader", subtopic2) == 0){

			// potvrdí end update
			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/bootloader/upload_end", Byzance::_macAddress);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);
		}

	} else {

		uint32_t part = 0;
		part = atoi(subtopic3);

		if (strcmp("main_firmware", subtopic2) == 0){

			BYZANCE_DEBUG("Normal firmware part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			Byzance::_extmem->write_data(PART_MAIN_FIRMWARE, (part*256), (char*)message.payload, message.payloadlen, false);

			//BYZANCE_DEBUG("part zapsan\n");

			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/main_firmware/%d", Byzance::_macAddress, (int)part);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

		} else if (strcmp("device_firmware", subtopic2) == 0){

			BYZANCE_DEBUG("Device firmware part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			Byzance::_extmem->write_data(PART_DEVICE_FIRMWARE, (part*256), (char*)message.payload, message.payloadlen, false);

			//BYZANCE_DEBUG("part zapsan\n");

			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/device_firmware/%d", Byzance::_macAddress, (int)part);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

		} else if (strcmp("backup_firmware", subtopic2) == 0){

			BYZANCE_DEBUG("Backup firmware part=%d\n", part);

			// v teto chvíli by měla být externí paměť promazaná z upload_start
			// poslední parametr je uvedený nepovinně proto, že před zápisem nebudu stránku promazávat
			Byzance::_extmem->write_data(PART_BACKUP_FIRMWARE, (part*256), (char*)message.payload, message.payloadlen, false);

			//BYZANCE_DEBUG("part zapsan\n");

			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/backup_firmware/%d", Byzance::_macAddress, (int)part);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

		} else if (strcmp("bootloader", subtopic2) == 0){

			BYZANCE_DEBUG("Bootloader part=%d\n", part);

			snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/command_out/bootloader/%d", Byzance::_macAddress, (int)part);
			Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);
		}
	}

    BYZANCE_DEBUG("-------------------\n");

}

void Byzance::mqttConfigArrived(MQTT::MessageData& md) {

	MQTT::Message &message = md.message;
	string topicName((char*) md.topicName.lenstring.data, md.topicName.lenstring.len);
	//BYZANCE_DEBUG("Incoming topic:%s\n", topicName.c_str());

    char responseTopicName[MQTT_MAX_TOPIC_SIZE];
	char payload[MQTT_MAX_PAYLOAD_SIZE];
	sprintf(payload, "ok");

	char subtopic2[100];
	char subtopic3[100];

	int i = 0;
	int res = 0;

	// načte druhý a třetí level topicu do proměnné
	res = Byzance::getSubtopic(topicName, subtopic2, 2);
	res = Byzance::getSubtopic(topicName, subtopic3, 3);

	// TODO: dodělat
	if (strcmp("set_firmware_autobackup", subtopic2) == 0) {

		snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/config_out/set_firmware_autobackup", Byzance::_macAddress);
		Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("set_datetime", subtopic2) == 0){

		snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/config_out/set_datetime", Byzance::_macAddress);
		Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("get_firmware_version", subtopic2) == 0){

		snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/config_out/get_firmware_version", Byzance::_macAddress);
		Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

	// TODO: dodělat
	} else if (strcmp("get_firmware_datetime", subtopic2) == 0){

		snprintf(responseTopicName, sizeof(responseTopicName), "yoda_%s/config_out/get_firmware_datetime", Byzance::_macAddress);
		Byzance::_client->publish(responseTopicName, payload, strlen(payload), MQTT::QOS1);

	}

}

// END class Byzance

// BEGIN class ByzanceDigitalInputRegistration
ByzanceDigitalInputRegistration::ByzanceDigitalInputRegistration(const char* name, void (*fptr)(bool)) {
    _name = name;
    _function.attach(fptr);
    Byzance::addDigitalInputRegistration(this);
}

const char* ByzanceDigitalInputRegistration::getName() {
    return _name;
}

void ByzanceDigitalInputRegistration::call(bool value) {
    _lastValue = value;
    _function.call(value);
}

bool ByzanceDigitalInputRegistration::getLastValue() {
    return _lastValue;
}
// END class ByzanceDigitalInputRegistration

// BEGIN class ByzanceAnalogInputRegistration
ByzanceAnalogInputRegistration::ByzanceAnalogInputRegistration(const char* name, void (*fptr)(float)) {
    _name = name;
    _function.attach(fptr);
    Byzance::addAnalogInputRegistration(this);
}

const char* ByzanceAnalogInputRegistration::getName() {
    return _name;
}

void ByzanceAnalogInputRegistration::call(float value) {
    _lastValue = value;
    _function.call(value);
}

float ByzanceAnalogInputRegistration::getLastValue() {
    return _lastValue;
}
// END class ByzanceAnalogInputRegistration

// BEGIN class ByzanceMessageInputRegistration
ByzanceMessageInputRegistration::ByzanceMessageInputRegistration(const char* name, void (*fptr)(ByzanceParser*)) {
    _name = name;
    _function.attach(fptr);
    Byzance::addMessageInputRegistration(this);
}

const char* ByzanceMessageInputRegistration::getName() {
    return _name;
}

void ByzanceMessageInputRegistration::call(ByzanceParser* value) {
    _function.call(value);
}
// END class ByzanceMessageInputRegistration

#endif
