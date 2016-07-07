
#ifndef BYZANCESERIALIZER_H
#define BYZANCESERIALIZER_H
 
//#include "mbed.h"
#include "ByzanceTypes.h"
#include "ByzanceProtocol.h"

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

#endif
