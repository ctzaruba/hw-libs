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
	SML_GetProcParameter_Req getProcParameterReq;
	SML_File smlFile;
	SML_Message* msgList[3];

	char* entries[2];

	char globalSignature[] = {0x00};
	char transactionId[] = {0x01, 0x02, 0x03, 0x04, 0x00};
	char clientId[] = {"ES-HDLC-Br"};
	char serverId[] = {0x0A, 0x01, 0x4C, 0x4F, 0x47, 0x00, 0x04, 0x4A, 0xA2, 0x6D, 0x00};
	char username[] = {0x00};
	char password[] = {0x00};
	char codepage[] = {0x00};
	char reqFileId[] = {0x01, 0x02, 0x03, 0x04, 00};
	uint8_t smlVersion = 1;

	openReq.clientId = clientId;
	openReq.serverId.data = serverId;
	openReq.serverId.len = 10;
	//openReq.serverId = serverId;
	openReq.codepage = codepage;
	openReq.username = username;
	openReq.password = password;
	openReq.reqFileId = reqFileId;
	openReq.smlVersion = &smlVersion;

	char entry0[] = {0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00};
	char entry1[] = {0x00, 0x02};
	char attribute[] = {0x00};

	entries[0] = entry0;
	entries[1] = entry1;

	getProcParameterReq.parameterTreePath.listSize = 1;
	getProcParameterReq.parameterTreePath.path_Entry = entries;
	getProcParameterReq.serverId.data = serverId;
	getProcParameterReq.serverId.len = 10;
	getProcParameterReq.username = username;
	getProcParameterReq.password = password;
	getProcParameterReq.attribute = attribute;

	closeReq.globalSignature = globalSignature;

	message1.abortOnError = 0;
	message1.groupNo = 0;
	message1.transactionId = transactionId;
	message1.messageBody.choiceTag = SML_MESSAGEBODY_OPEN_REQUEST;
	message1.messageBody.choiceValue.openRequest = &openReq;
	msgList[0] = &message1;

	message2.abortOnError = 0;
	message2.groupNo = 0;
	message2.transactionId = transactionId;
	message2.messageBody.choiceTag = SML_MESSAGEBODY_GETPROCPARAMETER_REQUEST;
	message2.messageBody.choiceValue.getProcParameterRequest = &getProcParameterReq;
	msgList[1] = &message2;

	message3.abortOnError = 0;
	message3.groupNo = 0;
	message3.transactionId = transactionId;
	message3.messageBody.choiceTag = SML_MESSAGEBODY_CLOSE_REQUEST;
	message3.messageBody.choiceValue.closeRequest = &closeReq;
	msgList[2] = &message3;

	smlFile.messages = msgList;
	smlFile.msgCount = 3;
	smlFile.version = smlVersion;

	closeReq.globalSignature = globalSignature;


	SML_Encode_Binary_Result res;

	res = sml_encode_file_binary(&smlFile);

	to_computer("*********************************************\n");
	to_computer("resultCode:: %d\n", res.resultCode);
	//to_computer("errorMessage:: %s\n", res.errorMessage);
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

