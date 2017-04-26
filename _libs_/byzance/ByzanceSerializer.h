
#ifndef BYZANCESERIALIZER_H
#define BYZANCESERIALIZER_H

#include "ByzanceTypes.h"
#include "ByzanceProtocol.h"

class ByzanceSerializer {
public:

    ByzanceSerializer();
    ~ByzanceSerializer();
    bool addByzanceInt(ByzanceInt value, const char position);
    bool addByzanceBool(ByzanceBool value, const char position);
    bool addByzanceFloat(ByzanceFloat value, const char position);
    bool addByzanceString(ByzanceStringConst value, const char position);
    bool addByzanceString(ByzanceString value, const char position);
    char* getValue();
    int getValueLen();

protected:
    char *_value;
    int _pointer;

    void reverseCopy(void *dst, const void *src, size_t n);
    void writeType(const char position, const char type);
};

#endif /* BYZANCESERIALIZER_H */
