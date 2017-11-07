
#ifndef BYZANCESERIALIZER_H
#define BYZANCESERIALIZER_H

#include "ByzanceTypes.h"
#include "ByzanceProtocol.h"


/**
* \class ByzanceSerializer
* \brief Brief TO DO. 
*
* Description TO DO
*/
class ByzanceSerializer {
public:

	/**
	* Constructor 
	*
	*/
    ByzanceSerializer();
    ~ByzanceSerializer();
    
	
	/**
	*  addByzanceInt
	*
	* \param
	* \param
	* \return
	*/ 
	bool addByzanceInt(ByzanceInt value, const char position);
    
	/**
	* addByzanceBool
	*
	* \param
	* \param
	* \return
	*/ 
	bool addByzanceBool(ByzanceBool value, const char position);
	
	/**
	* addByzanceFloat  
	*
	* \param
	* \param
	* \return
	*/ 
    bool addByzanceFloat(ByzanceFloat value, const char position);
    
	/**
	* addByzanceString  
	*
	* \param
	* \param
	* \return
	*/ 
	bool addByzanceString(ByzanceStringConst value, const char position);
    
	/**
	* addByzanceString  
	*
	* \param
	* \param
	* \return
	*/ 
	bool addByzanceString(ByzanceString value, const char position);
    
	/**
	*  getValue 
	*
	* \param
	* \param
	* \return
	*/ 
	char* getValue();
    
	/**
	*  getValueLen 
	*
	* \param
	* \param
	* \return
	*/ 
	int getValueLen();

protected:
    char *_value;
    int _pointer;

	/**
	*  reverseCopy 
	*
	* \param
	* \param
	* \return
	*/ 
    void reverseCopy(void *dst, const void *src, size_t n);
    
	/**
	*  writeType
	*
	* \param
	* \param
	* \return
	*/ 
	void writeType(const char position, const char type);
};

#endif /* BYZANCESERIALIZER_H */
