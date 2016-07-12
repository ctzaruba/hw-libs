#include "ByzanceCore.h"

#include "ByzanceDebug.h"
#include "ByzanceAnalogInputRegistration.h"
#include "ByzanceDigitalInputRegistration.h"
#include "ByzanceMessageInputRegistration.h"

#include "ByzanceSerializer.h"
#include "ByzanceParser.h"
#include "ByzanceMacros.h"

// static definitions
std::vector<ByzanceDigitalInputRegistration>                                                     *ByzanceCore::_digitalInputs;
std::vector<ByzanceAnalogInputRegistration>                                                      *ByzanceCore::_analogInputs;
std::vector<ByzanceMessageInputRegistration>                                                     *ByzanceCore::_messageInputs;

void ByzanceCore::add_digital_input_registration(ByzanceDigitalInputRegistration *registration) {
	if (ByzanceCore::_digitalInputs == NULL) {
		ByzanceCore::_digitalInputs = new vector<ByzanceDigitalInputRegistration>;
	}
    ByzanceCore::_digitalInputs->push_back(*registration);
}


void ByzanceCore::add_analog_input_registration(ByzanceAnalogInputRegistration *registration) {
	if (ByzanceCore::_analogInputs == NULL) {
		ByzanceCore::_analogInputs = new vector<ByzanceAnalogInputRegistration>;
	}
    ByzanceCore::_analogInputs->push_back(*registration);
}

void ByzanceCore::add_message_input_registration(ByzanceMessageInputRegistration *registration) {
	if (ByzanceCore::_messageInputs == NULL) {
		ByzanceCore::_messageInputs = new vector<ByzanceMessageInputRegistration>;
	}
    ByzanceCore::_messageInputs->push_back(*registration);
}

/*
 * return 0 = OK
 * cokoliv jiného = error
 */

int ByzanceCore::get_subtopic(string topic, char* subtopic, uint8_t level){

	int start = 0;
	int len = 0;

	// naplní do vektoru pozice lomítka
    vector<int> results = find_location(topic,'/');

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
vector<int> ByzanceCore::find_location(string sample, char c)
{
	vector<int> characterLocations;
    for(uint32_t i =0; i < sample.size(); i++)
        if(sample[i] == c)
        	characterLocations.push_back(i);

    return characterLocations;
}
