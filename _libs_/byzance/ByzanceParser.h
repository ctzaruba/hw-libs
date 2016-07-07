
#ifndef BYZANCEPARSER_H
#define BYZANCEPARSER_H
 
//#include "mbed.h"
#include "ByzanceTypes.h"

class ByzanceParser {
public:
    ByzanceParser(char *value, int valueLen);
    ~ByzanceParser();
    ByzanceInt getByzanceInt(const char position);
    ByzanceString getByzanceString(const char position);
    ByzanceBool getByzanceBool(const char position);
    ByzanceFloat getByzanceFloat(const char position);

protected:
    char *_value;
    int _valueLen;
    int _pointer;
    bool _end;

    char _argTypes[8];

    void reverseCopy(void *dst, const void *src, size_t n);
};

#endif
