
#include <string>

#define BYZANCE_MESSAGE_IN_1P(NAME, PARAM1, METHOD)\
void message_input_ ## NAME (PARAM1) METHOD;\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME , #PARAM1);

#define BYZANCE_MESSAGE_IN_2P(NAME, PARAM1, PARAM2, METHOD)\
void message_input_ ## NAME (PARAM1, PARAM2) METHOD;\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME , #PARAM1":"#PARAM2);

#define BYZANCE_MESSAGE_IN_3P(NAME, PARAM1, PARAM2, PARAM3, METHOD)\
void message_input_ ## NAME (PARAM1, PARAM2, PARAM3) METHOD;\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME , #PARAM1":"#PARAM2":"#PARAM3);

#define BYZANCE_MESSAGE_IN_4P(NAME, PARAM1, PARAM2, PARAM3, PARAM4, METHOD)\
void message_input_ ## NAME (PARAM1, PARAM2, PARAM3, PARAM4) METHOD;\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME , #PARAM1":"#PARAM2":"#PARAM3":"#PARAM4);

#define BYZANCE_MESSAGE_IN_5P(NAME, PARAM1, PARAM2, PARAM3, PARAM4, PARAM5, METHOD)\
void message_input_ ## NAME (PARAM1, PARAM2, PARAM3, PARAM4, PARAM5) METHOD;\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME , #PARAM1":"#PARAM2":"#PARAM3":"#PARAM4":"#PARAM5);

#define BYZANCE_MESSAGE_IN_6P(NAME, PARAM1, PARAM2, PARAM3, PARAM4, PARAM5, PARAM6, METHOD)\
void message_input_ ## NAME (PARAM1, PARAM2, PARAM3, PARAM4, PARAM5, PARAM6) METHOD;\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME , #PARAM1":"#PARAM2":"#PARAM3":"#PARAM4":"#PARAM5":"#PARAM6);

#define BYZANCE_MESSAGE_IN_7P(NAME, PARAM1, PARAM2, PARAM3, PARAM4, PARAM5, PARAM6, PARAM7, METHOD)\
void message_input_ ## NAME (PARAM1, PARAM2, PARAM3, PARAM4, PARAM5, PARAM6, PARAM7) METHOD;\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME , #PARAM1":"#PARAM2":"#PARAM3":"#PARAM4":"#PARAM5":"#PARAM6":"#PARAM7);

#define BYZANCE_MESSAGE_IN_8P(NAME, PARAM1, PARAM2, PARAM3, PARAM4, PARAM5, PARAM6, PARAM7, PARAM8, METHOD)\
void message_input_ ## NAME (PARAM1, PARAM2, PARAM3, PARAM4, PARAM5, PARAM6, PARAM7, PARAM8) METHOD;\
ByzanceMessageInputRegistration message_input_ ## NAME ## _registration( #NAME, message_input_ ## NAME , #PARAM1":"#PARAM2":"#PARAM3":"#PARAM4":"#PARAM5":"#PARAM6":"#PARAM7":"#PARAM8);

#define BYZANCE_MESSAGE_IN_ERROR_0P(...) _Pragma ("BYZANCE_MESSAGE_IN has 3-10 parameters (format is BYZANCE_MESSAGE_IN(NAME, PARAM1-PARAM8, METHOD))")

#define BYZANCE_MESSAGE_IN_ERROR_00P(...) _Pragma ("BYZANCE_MESSAGE_IN has 3-10 parameters (format is BYZANCE_MESSAGE_IN(NAME, PARAM1-PARAM8, METHOD))")

#define BYZANCE_GET_MESSAGE_MACRO(_00,_0,_1,_2,_3,_4,_5,_6,_7,_8,NAME,...) NAME
#define BYZANCE_MESSAGE_IN(...) BYZANCE_GET_MESSAGE_MACRO(__VA_ARGS__, BYZANCE_MESSAGE_IN_8P, BYZANCE_MESSAGE_IN_7P, BYZANCE_MESSAGE_IN_6P, BYZANCE_MESSAGE_IN_5P, BYZANCE_MESSAGE_IN_4P, BYZANCE_MESSAGE_IN_3P, BYZANCE_MESSAGE_IN_2P, BYZANCE_MESSAGE_IN_1P, BYZANCE_MESSAGE_IN_ERROR_0P, BYZANCE_MESSAGE_IN_ERROR_00P)(__VA_ARGS__)

#define ByzanceString std::string
#define ByzanceFloat float
#define ByzanceInt int
#define ByznaceBool bool

class ByzanceMessageInputRegistration {
public:
    ByzanceMessageInputRegistration(std::string name, void (*fptr)(void*));
    std::string getName();
    void call(void* value);
protected:
    std::string _name;
    FunctionPointerArg1<void, void*> _function;
};