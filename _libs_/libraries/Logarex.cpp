#include "Logarex.h"
#include "MbedCRC.h"
#include "Countdown.h"

REGISTER_DEBUG(Logarex);

/* 16bit low and high bytes copier */
#define low(x)    ((x) & 0xFF)
#define high(x)   (((x)>>8) & 0xFF)

Callback<void(uint8_t index)>	Logarex::_callback_disconnected;

Logarex::Logarex(PinName TX, PinName RX, PinName dir) {

	_hdlc = new HDLC(TX, RX, dir);
	if(_hdlc == NULL){
		__ERROR("MALLOC FAILED\n");
		return;
	}

	/*
	 * TODO: move mallocs to init function, because constructor canot return any value
	 */
	_buff_tx = (uint8_t*)malloc(LOGAREX_BUFF_SIZE);
	if(_buff_tx == NULL){
		__ERROR("MALLOC FAILED\n");
		return;
	}

	_buff_rx = (uint8_t*)malloc(LOGAREX_BUFF_SIZE);
	if(_buff_rx == NULL){
		__ERROR("MALLOC FAILED\n");
		return;
	}

	// sml tx buffer shares space with tx buffer (without sml)
	_sml_request.resultBinary = (unsigned char*)_buff_tx;

	_device_counter = 0;

}

Logarex::~Logarex(){

	delete _hdlc;
	delete _buff_tx;
	delete _buff_rx;
	//delete _res.resultBinary;
}

int Logarex::search_device(){

	int rc = 0;

	uint32_t len_in = 0;

	//_device_counter = 0;

	/*
	 * SEND BROADCAST PACKET
	 */
	hdlc_header header;

	header.addr_dest	= HDLC_ADDR_BROADCAST;
	header.addr_src		= HDLC_ADDR_SMGW;
	header.protocol		= DST_SAP_TLS_SML_COSEM;
	header.control		= CONTROL_UI;

	__DEBUG("going to search device\n");
	// send broadcast header with no data
	rc = _hdlc->tx(&header, NULL, 0);
	if(rc){
		__ERROR("search broadcast failed; tx rc = %d\n", rc);

		return -1;
	}

	__DEBUG("broadcast request sent to bus, data len = 0\n");

    Countdown count;
    count.countdown_ms(1000);

    uint8_t found_counter = 0;

	while(1){

		if(count.expired()){

			__DEBUG("search is finished, found %d devices\n", found_counter);

			// some device(s) in list
			if(found_counter){

				// return number of the new ones
				return found_counter;
			}

			// no devices found
			return -1;
		}

		__DEBUG("receiving response\n");
		rc = _hdlc->rx(&header, _buff_rx, &len_in);
		if(rc){
			__ERROR("rx rc = %d\n", rc);
			//return -1;
			continue;
		}

		__TRACE("rx header addr_dest = 0x%02X\n", header.addr_dest);
		__TRACE("rx header addr_src  = 0x%02X\n", header.addr_src);
		__TRACE("rx header protocol  = 0x%02X\n", header.protocol);
		__TRACE("rx header control   = 0x%02X\n", header.control);

		// there must be "CONTROL_UI" or "CONTROL_UA"
		if((header.control != CONTROL_UI) && (header.control != CONTROL_UA)){
			__ERROR("There is no CONTROL_UI or CONTROL_UA in response (expected 0x%02X or 0x%02X, found 0x%02X); len_in = %d\n", CONTROL_UI, CONTROL_UA, header.control, len_in);
			continue;
		}

		__DEBUG("response with CONTROL_UI found -> OK\n");

		//invalid size
		if(len_in!=sizeof(hdlc_slave)){
			__ERROR("invalid RX data size = %d, expected = %d\n", len_in, sizeof(hdlc_slave));
			continue;
		}

		__TRACE("rx data size OK = %d\n", len_in);

		hdlc_slave * tmp_dev;

		tmp_dev =  (hdlc_slave*)_buff_rx;

		__DEBUG("found device:\n");
		__DEBUG("addr = 0x%02X\n", tmp_dev->addr);
		__DEBUG("slot = 0x%02X\n", tmp_dev->slot);

		/*
		 * for ASCII representation (original is binary)
		 */
		char buff8[8];
		char server_id[32];

		memset(buff8, 0x00, 8);
		memset(server_id, 0x00, 32);

		// first 10 bytes is valid lmn_subs name; convert it from bin to ASCII
		for(uint32_t k = 0; k<10; k++){
			sprintf(buff8,"%02X", tmp_dev->lmn_subsc[k]);
			strcat(server_id, buff8);
		}

		__DEBUG("server ID = %s\n", server_id);

		for(uint32_t i = 0; i<sizeof(tmp_dev->sensor_id); i++){
			__TRACE("sensor_id[%d] = 0x%02X\n", i, tmp_dev->sensor_id[i]);
		}

		for(uint32_t i = 0; i<sizeof(tmp_dev->reserved); i++){
			__TRACE("reserved[%d] = 0x%02X\n", i, tmp_dev->reserved[i]);
		}

		// check if packet source addr == _device.addr
		if(header.addr_src!=tmp_dev->addr){
			__ERROR("receive struct contains different address than specified in source of msg\n");
			continue;
		}

		bool known = false;

		// check if device is already in list
		for(uint8_t i = 0; i<_device_counter; i++){

			// lmn_subsc id is in list
			if(strcmp((char*)_list[i].info.lmn_subsc, (char*)tmp_dev->lmn_subsc)==0){
				// update in list
				memcpy(&_list[i].info, tmp_dev, sizeof(hdlc_slave));
				__ERROR("%s:: dev %d (addr = 0x%02X) addr already known...\n", server_id, i, _list[i].info.addr);
				known = true;
			}
		}

		// unknown device - add to list
		if(!known){

			// add to list
			memcpy(&_list[_device_counter].info, tmp_dev, sizeof(hdlc_slave));
			__ERROR("%s:: dev %d (addr = 0x%02X) added to list ...\n", server_id, _device_counter, _list[_device_counter].info.addr);

			_device_counter++;

		}

		found_counter++;
	}

	return 0;

}

int Logarex::send_request(uint8_t index, cosem_obj* req, void* response, uint32_t* len, uint8_t* type){

	uint32_t len_in = 0;
	int rc = 0;

	hdlc_header head_tx;
	hdlc_header head_rx;

	memset(response, 0x00, 1);
	//response[0] = 0x00; // doesn't work because response is void
	*len = 0;
	*type = 0;

	// device is not connected
	// disconnect DISC->(DM or UA)
	// establish new connection (SNRM -> UA)
	if(!_list[index].connected){

		//  TODO: convert

		char buff8[8];
		char server_id[32];

		memset(buff8, 0x00, 8);
		memset(server_id, 0x00, 32);

		/*
		// first 10 bytes is valid lmn_subs name; convert it from bin to ASCII
		for(uint32_t k = 0; k<10; k++){
			sprintf(buff8,"%02X", _list[index].info.lmn_subsc);
			strcat(server_id, buff8);
		}

		__ERROR("%s:: dev %d (addr = 0x%02X) is not connected yet. Connecting...\n", server_id, index, _list[index].info.addr);
		*/

		DISC:

		/*
		 * SEND DISC -> RECEIVE DM
		 */
		head_tx.addr_dest	= _list[index].info.addr;
		head_tx.addr_src	= HDLC_ADDR_SMGW;
		head_tx.protocol	= DST_SAP_SYM_HDLC;
		head_tx.control		= CONTROL_DISC; 	// disconnect

		rc = query(index, &head_tx, NULL, 0, &head_rx, _buff_rx, &len_in);
		if(rc){
			__ERROR("dev %d (addr = 0x%02X) query 1 DISC -> DM error = %d\n", index, _list[index].info.addr, rc);
			//goto DISC;
			return -1;
		}

		/*
		 * SEND SNRM -> RECEIVE UA
		 */

		SNRM:
		head_tx.addr_dest	= _list[index].info.addr;
		head_tx.addr_src	= HDLC_ADDR_SMGW;
		head_tx.protocol	= DST_SAP_TLS_SML_COSEM;
		head_tx.control		= CONTROL_SNRM;

		rc = query(index, &head_tx, NULL, 0, &head_rx, _buff_rx, &len_in);
		if(rc){
			__ERROR("dev %d (addr = 0x%02X) query 2 SNRM -> UA error = %d\n", index, _list[index].info.addr, rc);
			//goto SNRM;
			return -2;
		}

		if(head_rx.control == CONTROL_UA){
			__ERROR("dev %d (addr = 0x%02X) is now connected\n", index, _list[index].info.addr);
			_list[index].connected = true;
		} else {
			__ERROR("device %d connection failed, response = %d instead of %d\n", index, head_rx.control, CONTROL_UA);
			return -66;
		}
	} else {
		__DEBUG("Device %d is already connected. Skipping connection\n", index);
	}

	/*
	 * SEND I-FRAME with SML -> RECEIVE RNR
	 */

	// generate SML request
	create_request(req, (char*)_list[index].info.lmn_subsc, 10, &_sml_request);

	head_tx.addr_dest	=_list[index].info.addr;
	head_tx.addr_src	= HDLC_ADDR_SMGW;
	head_tx.protocol	= DST_SAP_SML_COSEM;
	head_tx.control		= CONTROL_I;

	rc = query(index, &head_tx, _sml_request.resultBinary, _sml_request.length, &head_rx, _buff_rx, &len_in);
	if(rc){
		__ERROR("query 3 I-FRAME-> RNR error\n");
		return -3;
	}

	if(head_rx.control!=CONTROL_RNR){
		__ERROR("query 3: received %d instead of %d\n", head_rx.control, CONTROL_RNR);
		return -12;
	}

	/*
	 * SEND RR, receive I-frame with SML
	 */

	head_tx.addr_dest	= _list[index].info.addr;
	head_tx.addr_src	= HDLC_ADDR_SMGW;
	head_tx.protocol	= DST_SAP_SML_COSEM;
	head_tx.control		= CONTROL_RR; 	//

	rc = query(index, &head_tx, NULL, 0, &head_rx, _buff_rx, &len_in);
	if(rc){
		__ERROR("query 4 RR -> I-FRAME error, len = %d\n", len_in);
		return -4;
	}

	if(head_rx.control!=CONTROL_I){
		__ERROR("query 4: received %d instead of %d\n", head_rx.control, CONTROL_I);
		return -5;
	}

	rc = parse_response(_buff_rx + 8, response, len, type);
	if(rc){
		__ERROR("response parsing failed (err = %d)\n", rc);
		_list[index].error_parse++;
		return -5;
	}

	return 0;

}

int Logarex::clear(){

	int rc = 0;

	rc = _hdlc->clear();

	return rc;
}

int Logarex::get_counter(uint8_t* val){

	*val = _device_counter;

	return 0;
}

int Logarex::get_addr(uint8_t index, uint8_t* val){

	*val = _list[index].info.addr;

	return 0;
}

int Logarex::get_slot(uint8_t index, uint8_t* val){

	*val = _list[index].info.slot;

	return 0;
}

/*
 * return as binary
 */
int Logarex::get_lmn_subs(uint8_t index, uint8_t* val){

	memcpy((char*)val, (const char*)_list[index].info.lmn_subsc, 10);

	return 0;
}

/*
 * return as binary
 */
int Logarex::get_sensor_id(uint8_t index, uint8_t* val){

	memcpy((char*)val, (const char*)_list[index].info.sensor_id, 10);

	return 0;
}

int Logarex::get_error_tx(uint8_t index, uint32_t* val){
	*val = _list[index].error_tx;

	return 0;
}

int Logarex::get_error_rx(uint8_t index, uint32_t* val){
	*val = _list[index].error_rx;

	return 0;
}

int Logarex::get_error_parse(uint8_t index, uint32_t* val){
	*val = _list[index].error_parse;

	return 0;
}

int Logarex::get_failcounter(uint8_t index, uint32_t* val){
	*val = _list[index].failcounter;

	return 0;
}

bool Logarex::is_connected(uint8_t index){
	return _list[index].connected;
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

	int rc = 0;

	char transactionId[]	= {0x01, 0x02, 0x03, 0x04};
	char clientId[]			= {"ES-HDLC-Br"};
	char username[] 		= {0x00};
	char password[] 		= {0x00};
	char codepage[]			= {0x00};
	char reqFileId[]		= {0x01, 0x02, 0x03, 0x04};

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
	char entry1[] 	= {0x00, 0x02};
	char attribute[] = {0x00};

	entries[0].data = (char*)req;
	entries[0].len	= 9;
	entries[1].data = entry1;
	entries[1].len	= 2;

	getProcParameterReq.parameterTreePath.listSize		= 2;
	getProcParameterReq.parameterTreePath.path_Entry	= entries;
	getProcParameterReq.serverId.data	= server_id;
	getProcParameterReq.serverId.len	= server_id_len;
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

	rc = encoder.sml_encode_logarex(&smlFile, res);
	if(rc){
		__ERROR("SML encoding failed\n");
		return -15;
	}

	return 0;

}

/*
 * @return  0 ok
 * @return -1 SML parsing failed
 * @return -2 ATTENTION response (probably invalid OBIS in COSEM object)
 * @return -3 Unknown response type
 */
int Logarex::parse_response(uint8_t* buff_in, void* response, uint32_t* len, uint8_t* type){

	__DEBUG("before constructors\n");

	SML_File refFile;
	SMLParser parser;

	__DEBUG("going to parse\n");

	// the first 8 bytes is header + SML version info
	// we expect 3 messages in the response

	if(parser.sml_parse_file_binary(buff_in, 3, &refFile) != SML_PARSE_OK){
		__ERROR("SML parsing failed\n");

		memset(response, 0x00, 1);
		//response[0] = 0x00; // doesn't work because response is void
		*len = 0;
		*type = 0;

		return -1;
	}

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

		*type = tag_data;

		switch(tag_data){
		case SML_VALUE_BOOLEAN:
			{
				SML_Boolean* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.boolean;
				memcpy(response, content, 1);
				*len = 1;
			}
			break;
		case SML_VALUE_STRING:
			{
				SML_OctetString* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.string;
				memcpy(response, content->data, content->len);
				*len = content->len;
			}

			break;

		case SML_VALUE_UINT8:
			{
				uint8_t* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.uint8;
				memcpy(response, content, 1);
				*len = 1;

			}
			break;

		case SML_VALUE_UINT16:
			{

				uint16_t* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.uint16;
				memcpy(response, content, 2);
				*len = 2;

			}
			break;

		case SML_VALUE_UINT32:
			{

				uint32_t* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.uint32;
				memcpy(response, content, 4);
				*len = 4;

			}
			break;

		case SML_VALUE_UINT64:
			{
				uint64_t* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.uint64;

				memcpy(response, content, 8);
				*len = 8;

			}
			break;

		case SML_VALUE_INT8:
			{
				int8_t* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.int8;
				memcpy(response, content, 1);
				*len = 1;
			}
			break;

		case SML_VALUE_INT16:
			{
				int16_t* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.int16;
				memcpy(response, content, 2);
				*len = 2;
			}
			break;

		case SML_VALUE_INT32:
			{
				int32_t* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.int32;
				memcpy(response, content, 4);
				*len = 4;
			}
			break;

		case SML_VALUE_INT64:
			{
				int64_t* content = &resp_data->parameterValue->choiceValue.smlValue->choiceValue.int64;
				memcpy(response, content, 8);
				*len = 8;
			}
			break;

		}


	} else if(refFile.messages[1]->messageBody.choiceTag == SML_MESSAGEBODY_ATTENTION_RESPONSE){
		__ERROR("SML_MESSAGEBODY_ATTENTION_RESPONSE found\n");

		SML_Attention_Res* resp = refFile.messages[1]->messageBody.choiceValue.attentionResponse;

		__ERROR("assign ok\n");

		__ERROR("attention_msg_len= %d\n", resp->attentionMsg.len);
		for(uint32_t i = 0; i<resp->attentionMsg.len; i++){
			__ERROR("attention_msg[%d] = 0x%02X\n", i, resp->attentionMsg.data[i]);
		}

		__ERROR("attention_no_len	= %d\n", resp->attentionNo.len);
		for(uint32_t i = 0; i<resp->attentionNo.len; i++){
			__ERROR("attention_data[%d] = 0x%02X\n", i, resp->attentionNo.data[i]);
		}

		__ERROR("server_id len	= %d\n", resp->serverId.len);
		for(uint32_t i = 0; i<resp->serverId.len; i++){
			__ERROR("server_id[%d] = 0x%02X\n", i, resp->serverId.data[i]);
		}

		__ERROR("finished\n");

		return -2;

	} else{

		__ERROR("Unknown type of response\n");
		return -3;
	}

	return 0;
}

int Logarex::query(uint8_t index, hdlc_header* head_tx, const uint8_t* buff_tx, uint32_t len_tx, hdlc_header* head_rx, uint8_t* buff_rx, uint32_t* len_rx){

	int rc = 0;

	Timer t;
	t.start();

	__DEBUG("sending request start\n");

	__TRACE("TX addr_dest	= 0x%02X\n", head_tx->addr_dest);
	__TRACE("TX addr_src	= 0x%02X\n", head_tx->addr_src);
	__TRACE("TX protocol	= 0x%02X\n", head_tx->protocol);
	__TRACE("TX control		= 0x%02X\n", head_tx->control);

	/*
	// copy N(S) counter from list to newly created header (just for I-frames)
	if(head_tx->control == CONTROL_I){

		head_tx->cnt.n_s = _list[index].cnt.n_s;

		__ERROR(">>>>>>>> N(S) = %d\n", head_tx->cnt.n_s);

		// increment (or zero) sent counter in list
		_list[index].cnt.n_s++;
		if(_list[index].cnt.n_s>=8){
			_list[index].cnt.n_s = 0;
		}

	} else {
		head_tx->cnt.n_s = 0;
	}
	*/

	rc = _hdlc->tx(head_tx, buff_tx, len_tx);
	if(rc){
		__ERROR("sending request failed; tx rc = %d\n", rc);
		_list[index].error_tx++;
		_list[index].failcounter++;

		if(_list[index].failcounter>LOGAREX_MAX_FAIL_TRIES){
			_list[index].connected = false;
			__ERROR("Too many queries failed. Device %d considered as disconnected\n", index);

			if(_callback_disconnected){
				_callback_disconnected(index);
			}

		}

		return -1;
	}

	__DEBUG("receiving response\n");
	rc = _hdlc->rx(head_rx, buff_rx, len_rx);
	if(rc){

		//__ERROR("receive failed; rx rc = %d; error_rx = %d, failcounter = %d\n", rc, _list[index].error_rx, _list[index].failcounter);
		_list[index].error_rx++;
		_list[index].failcounter++;

		if(_list[index].failcounter>LOGAREX_MAX_FAIL_TRIES){
			_list[index].connected = false;
			__ERROR("Too many queries failed. Device %d considered as disconnected\n", index);

			if(_callback_disconnected){
				_callback_disconnected(index);
			}
		}

		return -2;
	}

	__TRACE("RX addr_dest	= 0x%02X\n", head_rx->addr_dest);
	__TRACE("RX addr_src	= 0x%02X\n", head_rx->addr_src);
	__TRACE("RX protocol	= 0x%02X\n", head_rx->protocol);
	__TRACE("RX control		= 0x%02X\n", head_rx->control);

	t.stop();

	// reset failcounter
	_list[index].failcounter = 0;

	__DEBUG("request took %d ms\n", t.read_ms());

	//Thread::wait(1000);

	return 0;

	/*
	// there must be "CONTROL_DM" in header.control
	if((header.control != CONTROL_DM) && (header.control != CONTROL_RNR) && (header.control != CONTROL_I) && (header.control != CONTROL_UA) && (header.control != CONTROL_RR) && (header.control != CONTROL_UI)){
		__ERROR("There is no CONTROL_DM or CONTROL_RNR or CONTROL_I or CONTROL_UA or CONTROL_RR or CONTROL_UI in response (expected 0x%02X or 0x%02X or 0x%02X or 0x%02X or 0x%02X or 0x%02X, found 0x%02X)\n", CONTROL_DM, CONTROL_RNR, CONTROL_I, CONTROL_UA, CONTROL_RR, CONTROL_UI, header.control);
		device->request_error++;
		return -11;
	}

	__DEBUG("CONTROL_DM found in response (len = %d) -> OK; took %d ms\n", len_in, t.read_ms());
	t.reset();
	 */

}

void Logarex::attach_disconnected(void (*function)(uint8_t index)) {
	__TRACE("attaching disconnected callback\n");
	//_callback_disconnected = callback(function);
}

