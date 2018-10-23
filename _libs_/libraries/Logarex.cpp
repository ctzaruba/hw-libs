#include "Logarex.h"
#include "MbedCRC.h"

REGISTER_DEBUG(Logarex);

/* 16bit low and high bytes copier */
#define low(x)    ((x) & 0xFF)
#define high(x)   (((x)>>8) & 0xFF)

Logarex::Logarex(PinName TX, PinName RX, PinName dir): _hdlc_ll(TX, RX, dir){

	_buff = (uint8_t*)malloc(512);

	_res.resultBinary = (unsigned char*)malloc(512);
	if(_res.resultBinary == NULL){
		__ERROR("MALLOC FAILED\n");
		while(1);
	}

}

Logarex::~Logarex(){
}

int Logarex::search_device(){

	//uint8_t buff_in[128];
	int len_in = 0;

	hdlc_header header;
	header.addr_dest	= HDLC_ADDR_BROADCAST;
	header.addr_src		= HDLC_ADDR_SMGW;
	header.protocol		= DST_SAP_TLS_SML_COSEM;
	header.control		= CONTROL_UI;

	// send broadcast header with no data
	_hdlc_ll.tx(&header, NULL, 0);

	__DEBUG("broadcast request sent to bus, data len = 0\n");

	// receive response, which should be struct with device informations
	hdlc_header	header_rx;

	int rc = 0;
	rc = _hdlc_ll.rx(&header_rx, _buff, &len_in, 2000);
	if(rc){
		__ERROR("rx rc = %d\n", rc);
		return -1;
	}

	__TRACE("rx header addr_dest = 0x%02X\n", header_rx.addr_dest);
	__TRACE("rx header addr_src  = 0x%02X\n", header_rx.addr_src);
	__TRACE("rx header protocol  = 0x%02X\n", header_rx.protocol);
	__TRACE("rx header control   = 0x%02X\n", header_rx.control);

	// there must be "CONTROL_UI" in header_rx.control with FBIT enabled
	if(header_rx.control != CONTROL_UI){
		__ERROR("There is no CONTROL_UI in response (expected 0x%02X, found 0x%02X)\n", CONTROL_UI, header_rx.control);
		return -11;
	}

	__DEBUG("response with CONTROL_UI found -> OK\n");

	//invalid size
	if(len_in!=sizeof(hdlc_slave)){
		__ERROR("invalid RX data size = %d, expected = %d\n", len_in, sizeof(hdlc_slave));
		return -2;
	}

	__TRACE("rx data size OK = %d\n", len_in);

	memcpy(&_device, _buff, sizeof(hdlc_slave));

	__DEBUG("found device:\n");
	__DEBUG("addr = 0x%02X\n", _device.addr);
	__DEBUG("slot = 0x%02X\n", _device.slot);

	for(uint32_t i = 0; i<sizeof(_device.lmn_subsc); i++){
		__TRACE("lmn_subs[%d] = 0x%02X\n", i, _device.lmn_subsc[i]);
	}

	for(uint32_t i = 0; i<sizeof(_device.sensor_id); i++){
		__TRACE("sensor_id[%d] = 0x%02X\n", i, _device.sensor_id[i]);
	}

	for(uint32_t i = 0; i<sizeof(_device.reserved); i++){
		__TRACE("reserved[%d] = 0x%02X\n", i, _device.reserved[i]);
	}

	// check if packet source addr == _device.addr
	if(header_rx.addr_src!=_device.addr){
		__ERROR("receive struct contains different address than specified in source of msg\n");
		return -3;
	}

	return 0;

}

int Logarex::send_request(cosem_obj* req){

	int len_in = 0;
	int rc = 0;

	hdlc_header header;
	hdlc_header	header_rx;

	/*
	 * SEND DISC -> RECEIVE DM
	 */
	header.addr_dest	= _device.addr;
	header.addr_src		= HDLC_ADDR_SMGW;
	header.protocol		= DST_SAP_SYM_HDLC;
	header.control		= CONTROL_DISC; 	// disconnect

	_hdlc_ll.tx(&header, NULL, 0);

	__DEBUG("CONTROL_DISC sent\n");

	rc = _hdlc_ll.rx(&header_rx, _buff, &len_in, 2000);
	if(rc){
		__ERROR("rx rc = %d\n", rc);
		return -1;
	}

	__TRACE("addr_dest	= 0x%02X\n", header_rx.addr_dest);
	__TRACE("addr_src	= 0x%02X\n", header_rx.addr_src);
	__TRACE("protocol	= 0x%02X\n", header_rx.protocol);
	__TRACE("control	= 0x%02X\n", header_rx.control);

	// there must be "CONTROL_DM" in header_rx.control
	if((header_rx.control != CONTROL_DM) && (header_rx.control != CONTROL_RNR)){
		__ERROR("There is no CONTROL_DM or CONTROL_RNR in response (expected 0x%02X or 0x%02X, found 0x%02X)\n", CONTROL_DM, CONTROL_RNR, header_rx.control);
		return -11;
	}

	__DEBUG("CONTROL_DM found in response -> OK\n");

	/*
	 * SEND SNRM -> RECEIVE UA
	 */
	header.addr_dest	= _device.addr;
	header.addr_src		= HDLC_ADDR_SMGW;
	header.protocol		= DST_SAP_TLS_SML_COSEM;
	header.control		= CONTROL_SNRM;

	_hdlc_ll.tx(&header, NULL, 0);
	__DEBUG("CONTROL_SNRM sent\n");

	rc = _hdlc_ll.rx(&header_rx, _buff, &len_in, 2000);
	if(rc){
		__ERROR("rx rc = %d\n", rc);
		return -1;
	}

	__TRACE("addr_dest	= 0x%02X\n", header_rx.addr_dest);
	__TRACE("addr_src	= 0x%02X\n", header_rx.addr_src);
	__TRACE("protocol	= 0x%02X\n", header_rx.protocol);
	__TRACE("control	= 0x%02X\n", header_rx.control);

	// there must be "CONTROL_UA" or "CONTROL_DM" in header_rx.control
	if((header_rx.control != CONTROL_UA)&&(header_rx.control != CONTROL_DM)){
		__ERROR("There is no CONTROL_UA or CONTROL_DM in response (expected 0x%02X or expected 0x%02X, found 0x%02X)\n", CONTROL_UA, CONTROL_DM, header_rx.control);
		return -12;
	}

	__DEBUG("CONTROL_UA found in response -> OK\n");

	/*
	 * SEND I-FRAME -> RECEIVE RNR
	 */

	//SML_Encode_Binary_Result res;

	create_request(req, (char*)_device.lmn_subsc, 10, &_res);

	header.addr_dest	= _device.addr;
	header.addr_src		= HDLC_ADDR_SMGW;
	header.protocol		= DST_SAP_SML_COSEM;
	header.control		= CONTROL_I;

	_hdlc_ll.tx(&header, _res.resultBinary, _res.length);

	__DEBUG("CONTROL_I with SML sent, len = %d\n", _res.length);

	rc = _hdlc_ll.rx(&header_rx, _buff, &len_in, 2000);
	if(rc){
		__ERROR("rx rc = %d\n", rc);
		return -1;
	}

	__TRACE("addr_dest	= 0x%02X\n", header_rx.addr_dest);
	__TRACE("addr_src	= 0x%02X\n", header_rx.addr_src);
	__TRACE("protocol	= 0x%02X\n", header_rx.protocol);
	__TRACE("control	= 0x%02X\n", header_rx.control);

	// there must be "CONTROL_RNR" in header_rx.control. N(R), which means 3 highest bits are ignored here
	if(((header_rx.control) != CONTROL_RNR) && (header_rx.control!=CONTROL_UI) && (header_rx.control!=CONTROL_UA)){
		__ERROR("There is no CONTROL_RNR in response (expected 0x%02X or 0x%02X or 0x%02X, found 0x%02X)\n", CONTROL_RNR, CONTROL_UI, CONTROL_UA, header_rx.control);
		return -12;
	}

	__DEBUG("CONTROL_RNR found in response -> OK\n");

	/*
	 * SEND RR, receive I-frame with SML
	 */

	header.addr_dest	= _device.addr;
	header.addr_src		= HDLC_ADDR_SMGW;
	header.protocol		= DST_SAP_SML_COSEM;
	header.control		= CONTROL_RR; 	//

	_hdlc_ll.tx(&header, _res.resultBinary, _res.length);
	__DEBUG("CONTROL_RR sent, len = %d\n", _res.length);

	rc = _hdlc_ll.rx(&header_rx, _buff, &len_in, 2000);
	if(rc){
		__ERROR("rx rc = %d\n", rc);
		return -1;
	}

	__TRACE("addr_dest	= 0x%02X\n", header_rx.addr_dest);
	__TRACE("addr_src	= 0x%02X\n", header_rx.addr_src);
	__TRACE("protocol	= 0x%02X\n", header_rx.protocol);
	__TRACE("control	= 0x%02X\n", header_rx.control);

	// there must be "CONTROL_I" in header_rx.control. N(R) and N(S) are ignored here
	if((header_rx.control) != CONTROL_I){
		__ERROR("There is no CONTROL_I in response (expected 0x%02X, found 0x%02X)\n", CONTROL_I, header_rx.control);
		return -12;
	}

	__ERROR("CONTROL_I with SML found in response (len = %d) -> OK\n", len_in);

	SML_File refFile;
	SMLParser parser;

	// the first 8 bytes is header + SML version info
	// we expect 3 messages in the response
	if(parser.sml_parse_file_binary(_buff+8, 3, &refFile) == SML_PARSE_OK){
		__DEBUG("parsing OK\n");

		if(refFile.messages[1]->messageBody.choiceTag == SML_MESSAGEBODY_GETPROCPARAMETER_RESPONSE){
			__TRACE("SML_MESSAGEBODY_GETPROCPARAMETER_RESPONSE found\n");

			SML_GetProcParameter_Res* resp = refFile.messages[1]->messageBody.choiceValue.getProcParameterResponse;

			__TRACE("TreePath.listSize = %d\n", resp->parameterTreePath.listSize); //2

			SML_Tree* resp_data = resp->parameterTree.child_List->tree_Entry;

			__TRACE("data len = %d\n", resp_data->parameterName.len);
			for(uint32_t i = 0; i<resp_data->parameterName.len; i++){
				__TRACE("data[%d] = 0x%02X\n", i, resp_data->parameterName.data[i]);
			}

			uint8_t tag_data = resp_data->parameterValue->choiceValue.smlValue->choiceTag;

			__TRACE("val = 0x%02X\n", resp_data->parameterValue->choiceTag);  // 0x01 - > data are SML_Value type
			__TRACE("tag_data = 0x%02X\n", tag_data); // 0x02 - second field of SMLValue is byte-list (=string)

			switch(tag_data){
			case SML_VALUE_STRING:
				{
				SML_OctetString* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.string;

				__DEBUG("content len = %d\n", content->len);
				for(uint32_t i = 0; i<content->len; i++){
					__DEBUG("content[%d] = 0x%02X\n", i, content->data[i]);
				}
				}

				break;

			case SML_VALUE_UINT64:
				{
				uint64_t* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.uint64;
				__TRACE("content data = 0x%08X\n", *content);

				uint8_t array[8];
				float result = 0;

				// recalc from uint64_t to float
				memcpy(array, content, 8);
				for(uint32_t i = 0; i<8; i++){
					__TRACE("data[%d] = 0x%02X\n", i, array[i]);
					result+=(float)(array[i])*(pow(2,i*8));
				}

				result /= 10000.0;

				__DEBUG("result = %f\n", result);

				}
				break;

			}


		} else if(refFile.messages[1]->messageBody.choiceTag == SML_MESSAGEBODY_ATTENTION_RESPONSE){
			__ERROR("SML_MESSAGEBODY_ATTENTION_RESPONSE found\n");

			SML_Attention_Res* resp = refFile.messages[1]->messageBody.choiceValue.attentionResponse;

			__ERROR("assign ok\n");

			__ERROR("msg	= %d\n", resp->attentionMsg.len);
			__ERROR("no		= %d\n", resp->attentionNo.len);

			for(uint32_t i = 0; i<resp->attentionNo.len; i++){
				__ERROR("no.data[%d] = 0x%02X\n", i, resp->attentionNo.data[i]);
			}

			__ERROR("len	= %d\n", resp->serverId.len);
			for(uint32_t i = 0; i<resp->serverId.len; i++){
				__ERROR("no.Id[%d] = 0x%02X\n", i, resp->serverId.data[i]);
			}

			__ERROR("finished\n");

		} else{

			__ERROR("Unknown type of response\n");
		}

	} else {
		__ERROR("***********************PARSING FAILED\n");
	}

	return 0;

}


int Logarex::create_request(cosem_obj* req, char* server_id, int server_id_len, SML_Encode_Binary_Result* res){

	SML_Message message1;
	SML_Message message2;
	SML_Message message3;
	SML_PublicOpen_Req openReq;
	SML_PublicClose_Req closeReq;
	SML_GetProcParameter_Req getProcParameterReq;
	SML_File smlFile;
	SML_Message* msgList[3];

	//SML_Encode_Binary_Result res;

	char transactionId[] = {0x01, 0x02, 0x03, 0x04};
	char clientId[]		= {"ES-HDLC-Br"};
	//char serverId[]		= {0x0A, 0x01, 0x4C, 0x4F, 0x47, 0x00, 0x04, 0x4A, 0xA2, 0x6C};
	//char serverId[]		= {0x0A, 0x01, 0x4C, 0x4F, 0x47, 0x00, 0x04, 0x4A, 0xA2, 0x6D};
	char username[] 	= {0x00};
	char password[] 	= {0x00};
	char codepage[]		= {0x00};
	char reqFileId[]	= {0x01, 0x02, 0x03, 0x04};

	openReq.clientId.data	= clientId;
	openReq.clientId.len	= 10;
	openReq.serverId.data	= server_id;
	openReq.serverId.len	= server_id_len;
	openReq.codepage.data	= codepage;
	openReq.codepage.len	= 0;
	openReq.username.data	= username;
	openReq.username.len	= strlen(username);
	openReq.password.data	= password;
	openReq.password.len	= strlen(password);
	openReq.reqFileId.data	= reqFileId;
	openReq.reqFileId.len	= 4;
	openReq.smlVersion		= NULL;

	SML_OctetString entries[2];
	//char entry0[] 	= {0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00}; // fw version
	//char entry0[] 	= {0x01, 0x00, 0x01, 0x08, 0x00, 0xFF, 0x80, 0x02, 0x00}; // Meter reading for active energy in the direction +A
	//char entry0[] 	= {0x01, 0x00, 0x96, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00}; // Device firmware version
	char entry1[] 	= {0x00, 0x02};
	char attribute[] = {0x00};

	entries[0].data = (char*)req;
	//entries[0].data = entry0;
	entries[0].len	= 9;
	entries[1].data = entry1;
	entries[1].len	= 2;

	getProcParameterReq.parameterTreePath.listSize		= 2;
	getProcParameterReq.parameterTreePath.path_Entry	= entries;
	getProcParameterReq.serverId.data	= (char*)_device.lmn_subsc;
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

	SMLEncoder encoder;
	int rc = 0;
	rc = encoder.sml_encode_logarex(&smlFile, res);

	/*
	 * TODO: return the real parsing result
	 */

	return 0;

}

