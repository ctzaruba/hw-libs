#include "byzance.h"

#include "smllib_types.h"
#include "smllib_test.h"

#include "smllib_encode.h"
#include "smllib_parse.h"
#include "smllib_test.h"
#include "smllib_tools.h"

void to_computer(const char* format, ...);

#define BYZANCE_OVER_USB 0

#if BYZANCE_OVER_USB
	USBSerial	usb(0x1f00, 0x2012, 0x0001, false);
#else
	Serial		pc(SERIAL_TX, SERIAL_RX); // tx, rx
#endif

void pre_init(){

	#if BYZANCE_OVER_USB
		ByzanceLogger::init(&usb);
	#else
		ByzanceLogger::init(&pc);
		pc.baud(115200);
	#endif

	ByzanceLogger::set_level(DEBUG_LEVEL_TRACE);
	ByzanceLogger::enable_prefix(false);

}

void init(){

	Thread::wait(5000);

	SML_Message message1;
	SML_Message message2;
	SML_Message message3;
	SML_PublicOpen_Req openReq;
	SML_PublicClose_Req closeReq;
	SML_GetList_Req getListReq;
	SML_File smlFile;
	SML_Message* msgList[3];

	char globalSignature[] = {"MySignature"};
	char transactionId[] = {"SML_File_Test"};
	char clientId[] = {"MyClient"};
	char serverId[] = {"MyServer"};
	char listName[] = {"MyList"};
	char username[] = {"MyUser"};
	char password[] = {"MyPassword"};
	char codepage[] = {"MyCodepage"};
	char reqFileId[] = {"MyReqFileId"};
	uint8_t smlVersion = 1;

	openReq.clientId = clientId;
	openReq.serverId = serverId;
	openReq.codepage = codepage;
	openReq.username = username;
	openReq.password = password;
	openReq.reqFileId = reqFileId;
	openReq.smlVersion = &smlVersion;

	getListReq.clientId = clientId;
	getListReq.serverId = serverId;
	getListReq.listName = listName;
	getListReq.username = username;
	getListReq.password = password;

	closeReq.globalSignature = globalSignature;

	message1.abortOnError = 3;
	message1.groupNo = 3;
	message1.transactionId = transactionId;
	message1.messageBody.choiceTag = SML_MESSAGEBODY_OPEN_REQUEST;
	message1.messageBody.choiceValue.openRequest = &openReq;
	msgList[0] = &message1;

	message2.abortOnError = 3;
	message2.groupNo = 3;
	message2.transactionId = transactionId;
	message2.messageBody.choiceTag = SML_MESSAGEBODY_GETLIST_REQUEST;
	message2.messageBody.choiceValue.getListRequest = &getListReq;
	msgList[1] = &message2;

	message3.abortOnError = 3;
	message3.groupNo = 3;
	message3.transactionId = transactionId;
	message3.messageBody.choiceTag = SML_MESSAGEBODY_CLOSE_REQUEST;
	message3.messageBody.choiceValue.closeRequest = &closeReq;
	msgList[2] = &message3;

	smlFile.messages = msgList;
	smlFile.msgCount = 3;
	smlFile.version = smlVersion;

	closeReq.globalSignature = globalSignature;

	/*
	typedef struct SML_Encode_Binary_Result {
		int resultCode;
		char* errorMessage;
		unsigned char* resultBinary;
		uint32_t length;
	} SML_Encode_Binary_Result;
	*/

	SML_Encode_Binary_Result res;

	res = sml_encode_file_binary(&smlFile);
	//sml_encode_parse_file_test(&smlFile);

	to_computer("*********************************************\n");
	to_computer("resultCode:: %d\n", res.resultCode);
	to_computer("errorMessage:: %s\n", res.errorMessage);
	to_computer("length:: %d\n", res.length);

	for(uint32_t i = 0; i<res.length; i++){
		to_computer("msg = 0x%02X\n", res.resultBinary[i]);
	}
	to_computer("*********************************************\n");

}

void loop() {

	to_computer("IODA running...\n");

	Thread::wait(1000);

}

void to_computer(const char* format, ...){

	char buffer[256];

	va_list arg;
	va_start (arg, format);
	vsnprintf(buffer, 256, format, arg);
	va_end (arg);

	#if BYZANCE_OVER_USB
		usb.printf(buffer);
	#else
		pc.printf(buffer);
	#endif

}

