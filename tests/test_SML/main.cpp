#include "byzance.h"

#include "smllib_types.h"
#include "smllib_test.h"

#include "smllib_encode.h"
#include "smllib_parse.h"
#include "smllib_test.h"
#include "smllib_tools.h"

#include "sample_request.h"
#include "sample_response.h"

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

SML_File smlFileIn;
SML_Encode_Binary_Result result;
SML_Message message1;
SML_Message message2;
SML_Message message3;
SML_PublicOpen_Req openReq;
SML_PublicClose_Req closeReq;
SML_GetProcParameter_Req getProcParameterReq;
SML_File smlFile;
SML_Message* msgList[3];

void init(){

	//Thread::wait(5000);

	/*******************************************
	 *
	 * 			REQUEST TEST
	 *
	 *******************************************/

	SML_OctetString entries[2];

	//char globalSignature[] = {0x00};
	char transactionId[] = {0x01, 0x02, 0x03, 0x04};
	char clientId[]		= {"ES-HDLC-Br"};
	char serverId[]		= {0x0A, 0x01, 0x4C, 0x4F, 0x47, 0x00, 0x04, 0x4A, 0xA2, 0x6D};
	char username[] 	= {0x00};
	char password[] 	= {0x00};
	char codepage[]		= {0x00};
	char reqFileId[]	= {0x01, 0x02, 0x03, 0x04};

	openReq.clientId.data	= clientId;
	openReq.clientId.len	= 10;
	openReq.serverId.data	= serverId;
	openReq.serverId.len	= 10;
	openReq.codepage.data	= codepage;
	openReq.codepage.len	= 0;
	openReq.username.data	= username;
	openReq.username.len	= strlen(username);
	openReq.password.data	= password;
	openReq.password.len	= strlen(password);
	openReq.reqFileId.data	= reqFileId;
	openReq.reqFileId.len	= 4;
	openReq.smlVersion		= NULL;

	char entry0[] 	= {0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00};
	char entry1[] 	= {0x00, 0x02};
	char attribute[] = {0x00};

	entries[0].data = entry0;
	entries[0].len	= 9;
	entries[1].data = entry1;
	entries[1].len	= 2;

	getProcParameterReq.parameterTreePath.listSize		= 2;
	getProcParameterReq.parameterTreePath.path_Entry	= entries;
	getProcParameterReq.serverId.data	= serverId;
	getProcParameterReq.serverId.len	= 10;
	getProcParameterReq.username.data	= username;
	getProcParameterReq.username.len	= strlen(username);
	getProcParameterReq.password.data	= password;
	getProcParameterReq.password.len	= strlen(password);
	getProcParameterReq.attribute.data	= attribute;
	getProcParameterReq.attribute.len	= 0;

	closeReq.globalSignature = NULL;

	message1.abortOnError = 0;
	message1.groupNo = 0;
	message1.transactionId.data = transactionId;
	message1.transactionId.len	= 4;
	message1.messageBody.choiceTag = SML_MESSAGEBODY_OPEN_REQUEST;
	message1.messageBody.choiceValue.openRequest = &openReq;
	msgList[0] = &message1;

	message2.abortOnError = 0;
	message2.groupNo = 0;
	message2.transactionId.data = transactionId;
	message2.transactionId.len	= 4;
	message2.messageBody.choiceTag = SML_MESSAGEBODY_GETPROCPARAMETER_REQUEST;
	message2.messageBody.choiceValue.getProcParameterRequest = &getProcParameterReq;
	msgList[1] = &message2;

	message3.abortOnError = 0;
	message3.groupNo = 0;
	message3.transactionId.data = transactionId;
	message3.transactionId.len	= 4;
	message3.messageBody.choiceTag = SML_MESSAGEBODY_CLOSE_REQUEST;
	message3.messageBody.choiceValue.closeRequest = &closeReq;
	msgList[2] = &message3;

	smlFile.messages = msgList;
	smlFile.msgCount = 3;
	smlFile.version = (uint8_t)NULL;

	closeReq.globalSignature = NULL;

	SML_Encode_Binary_Result res;
	//SML_Encode_Binary_Result res2;

	//res1 = sml_encode_file_binary(&smlFile);
	res = sml_transport_encode_file(&smlFile);

	//res2 = sml_transport_encode_message((SML_Message*)res1.resultBinary);

	to_computer("*********************************************\n");
	to_computer("resultCode:: %d\n", res.resultCode);
	to_computer("length_GENERATED:: %d\n", res.length);
	to_computer("length_SAMPLE:: %d\n", sizeof(sample_request));


	/*
	 // compare binaries
	for(uint32_t i = 0; i<120; i++){
		if(res.resultBinary[i] == sample_request[i+8]){
			to_computer("msg byte %d = OK (0x%02X)\n", i, res.resultBinary[i]);
		} else {
			to_computer("msg byte %d = ERROR (0x%02X vs. 0x%02X)\n", i, res.resultBinary[i], sample_request[i+8]);
		}
	}
	*/
	for(uint32_t i = 0; i<res.length; i++){
		to_computer("res byte %d = 0x%02X\n", i, res.resultBinary[i]);
	}


	to_computer("*********************************************\n");

	/*******************************************
	 *
	 * 			RESPONSE TEST
	 *
	 *******************************************/
	SML_File smlFileOut;
	SML_File refFile;

	to_computer("***********************msgcount before = %d\n", smlFileOut.msgCount);

	if(sml_parse_file_binary(sample_response+8, 3, &refFile) == SML_PARSE_OK){
		to_computer("***********************PARSING OKAY\n");

			//to_computer("=== TAG = 0x%08X\n", refFile.messages[1]->messageBody.choiceTag);


		if(refFile.messages[1]->messageBody.choiceTag == SML_MESSAGEBODY_GETPROCPARAMETER_RESPONSE){
			to_computer("SML_MESSAGEBODY_GETPROCPARAMETER_RESPONSE found\n");

			to_computer("TreePath.listSize = %d\n", refFile.messages[1]->messageBody.choiceValue.getProcParameterResponse->parameterTreePath.listSize);

			to_computer("data[0] = 0x%02X\n", refFile.messages[1]->messageBody.choiceValue.getProcParameterResponse->parameterTree.child_List->tree_Entry->parameterName.data[0]); // 0x00
			to_computer("data[1] = 0x%02X\n", refFile.messages[1]->messageBody.choiceValue.getProcParameterResponse->parameterTree.child_List->tree_Entry->parameterName.data[1]); // 0x02
			to_computer("len     = 0x%02X\n", refFile.messages[1]->messageBody.choiceValue.getProcParameterResponse->parameterTree.child_List->tree_Entry->parameterName.len); // zatim 0

			to_computer("cho_tag = 0x%02X\n", refFile.messages[1]->messageBody.choiceValue.getProcParameterResponse->parameterTree.child_List->tree_Entry->parameterValue->choiceTag);  // 0x01 - > data are SML_Value type
			to_computer("cho_tag = 0x%02X\n", refFile.messages[1]->messageBody.choiceValue.getProcParameterResponse->parameterTree.child_List->tree_Entry->parameterValue->choiceValue.smlValue->choiceTag); // 0x02 - second field of SMLValue is byte-list (=string)
			to_computer("cho_tag = 0x%02X\n", refFile.messages[1]->messageBody.choiceValue.getProcParameterResponse->parameterTree.child_List->tree_Entry->parameterValue->choiceValue.smlValue->choiceValue.string[0]); // 0x30
			to_computer("cho_tag = 0x%02X\n", refFile.messages[1]->messageBody.choiceValue.getProcParameterResponse->parameterTree.child_List->tree_Entry->parameterValue->choiceValue.smlValue->choiceValue.string[1]); // 0x31



		}

	} else {
		to_computer("***********************PARSING FAILED\n");
	}

}

void loop() {

	to_computer("IODA running...; ip = %s\n", Byzance::get_ip_address());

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

