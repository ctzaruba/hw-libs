#include "mbed.h"

#include "ByzanceSerializer.h"
#include "ByzanceProtocol.h"
//#include "ByzanceDebug.h"
                           
ByzanceSerializer::ByzanceSerializer() {
	_value = (char*)malloc(BYZNACE_PROTOCOL_PACKET_MAX_LEN);
	_value[0] = BYZANCE_PROTOCOL_VERSION_1;
	_value[1] = BYZANCE_PROTOCOL_NO_TYPE;
	_value[2] = BYZANCE_PROTOCOL_NO_TYPE;
	_value[3] = BYZANCE_PROTOCOL_NO_TYPE;
	_value[4] = BYZANCE_PROTOCOL_NO_TYPE;
	_pointer = 5;
}

ByzanceSerializer::~ByzanceSerializer() {
	free(_value);
}

bool ByzanceSerializer::addByzanceINTEGER(ByzanceInt value, const char position) {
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

bool ByzanceSerializer::addByzanceBOOLEAN(ByzanceBool value, const char position) {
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

bool ByzanceSerializer::addByzanceFLOAT(ByzanceFloat value, const char position) {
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

bool ByzanceSerializer::addByzanceSTRING(ByzanceStringConst value, const char position) {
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

bool ByzanceSerializer::addByzanceSTRING(ByzanceString value, const char position) {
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

char* ByzanceSerializer::getValue() {
	return _value;
}

int ByzanceSerializer::getValueLen() {
	return _pointer;
}

void ByzanceSerializer::reverseCopy(void *dst, const void *src, size_t n)
{
	size_t i;
	for (i=0; i < n; ++i)
		((char*)dst)[n-1-i] = ((char*)src)[i];
}

void ByzanceSerializer::writeType(const char position, const char type) {
	int pos = 1+((position-1)/2);
	if (position % 2) {
		_value[pos] |= (type << 4) & 0xF0;
	} else {
		_value[pos] |= type & 0x0F;
	}
}
