/************************************************
 *
 * SML REQUEST (device firmware version)
 *
 ************************************************/

// PC -> ELECTROMETER
7E // HDLC start
A0 // HDLC ?
97 // msglen
78 // address (získaná z broacast)
07 02 07 10 EE C2 ????
1B 1B 1B 1B // escape merkmale
01 01 01 01 // version 1
(00) 76 // list with 6 fields (SML_Message)
(01) 05 // octet string with 4 bytes:: 01 02 03 04 (transactionId)
(02) 62 // uint8:: 00 (groupNo)
(03) 62 // uint8:: 00 (abortOnError)
(0400) 72 // list with 2 fields (SML_MessageBody)
(0401) 65 // uint32:: 00 00 01 00 (SML_PublicOpen.Req)
(040200) 77 // list with 7 fields
(040201) 01 // octet string with 0 bytes (codepage)
(040202) 0B // octet string with 0x0B bytes (11-1) bytes:: 45 53 2D 48 44 4C 43 2D 42 72 //ES-HDLC-Br ASCII string (clientId)
(040203) 05 // octet string with 5-1 bytes:: 01 02 03 04 (reqField)
(040204) 0B // octet string with 10 bytes:: 0A 01 4C 4F 47 00 04 4A A2 6D (serverId)
(040205) 01 // octet string with 0 bytes (username)
(040206) 01 // octet string with 0 bytes (password)
(040207) 01 // octet string with 0 bytes (smlVersion)
(05) 63 // unsigned 16:: 4D 11 (crc16)
(06) 00 // endOfSmlMsg (SML_PublicOpen.Req)
(00) 76 // list with 6 fields (SML_Message)
(01) 05 // octet string with 4 bytes:: 01 02 03 04 (transactionId)
(02) 62 // uint8:: 00 (groupNo)
(03) 62 // uint8:: 00 (abortOnError)
(0400) 72 // list with 2 fields (SML_MessageBody)
(0401) 65 // uint32:: 00 00 05 00 (SML_GetProcParameter.Req)
(040200) 75 // list with 5 fields
(040201) 0B // octet string with 0x0B bytes (11-1) bytes:: 0A 01 4C 4F 47 00 04 4A A2 6D (serverId)
(040202) 01 // octet string with 0 bytes (username)
(040203) 01 // octet string with 0 bytes (password)
(04020400) 72 // list with 2 fields (parameterTreePath)
(04020401) 0A // octet string with 0A bytes (10-1) 01 00 00 02 00 00 ***obis code 1.0.0.2.0.0 (device firmware version)*** + 00 01 00 (path_Entry_1)
(04020402) 03 // octet string with 2 bytes 00 02 (path_Entry_2)
(040205) 01 // octet string with 0 bytes (attribute)
(05) 63 // uint16:: 80 E5 (crc16)
(06) 00 // endOfSmlMsg (SML_GetProcParameter.Req)
(00) 76 // list with 6 fields (SML_MessageBody)
(01) 05 // octet string with 4 bytes:: 01 02 03 04 (transactionId)
(02) 62 // uint8:: 00 (groupNo)
(03) 62 // uint8:: 00 (abortOnError)
(00) 72 // list with 2 fields (SML_MessageBody)
(0401) 65 // uint32:: 00 00 02 00 // (SML_PublicClose.Req) 
(040200) 71 // list with 1 field // (globalSignature) 
(040201) 01 // octet stream with 0 bytes (SML_signature)
(05) 63 // uint16:: 67 EF (crc16)
(06) 00 // endOfSmlMsg (SML_PublicClose.Req)
00 // 1 padding zero as specified in Anzahl von Bytes
1B 1B 1B 1B // escape merkmal
1A 01 31 73 // 1a XX YY ZZ; Anzahl von Bytes; Prüfsumme MSB, LSB (SML CRC)
16 9D // HDLC fcs (CRC)
7E // HDLC end

/************************************************
 *
 * SML RESPONSE (device firmware version)
 *
 ************************************************/
// ELECTROMETER -> PC
7E // HDLC start
A0 // HDLC ?
B3 // msglen
02 07 78 07 32 CB FF ????
1B 1B 1B 1B // escape merkmal
01 01 01 01 // version 1
(00) 76 // list with 6 fields (SML_Message)
(01) 05 // octet string with 4 bytes:: 01 02 03 04 (transactionId)
(02) 62 // uint8_t:: 00 (groupNo)
(03) 62 // uint8_t:: 00 (abortOnError)
(0400) 72 // list with 2 fields (SML_MessageBody)
(0401) 65 // uint32:: 00 00 01 01 (SML_PublicOpen.Res)
(040200) 76 // list with 6 fields
(040201) 01 // octet string with 0 bytes (codepage)
(040202) 0B // octet string with 11-1 bytes:: 45 53 2D 48 44 4C 43 2D 42 72 //ES-HDLC-Br ASCII string (clientId)
(040203) 05 // octet string with 4 bytes:: 01 02 03 04 (reqField)
(040204) 0B // octet string with 11-1 bytes:: 0A 01 4C 4F 47 00 04 4A A2 6D (serverId)
(04020500) 72 // list with 2 fields (SML_Time)
(04020501) 62 // uint8:: 01 (secIndex)
(04020502) 65 // uint32:: 00 01 9A 82 (Unsigned32)
(040206) 01 // octet string with 0 bytes (smlVersion)
(05) 63 // uint16:: C0 25 (crc16)
(06) 00 // end of endOfSmlMsg (SML_PublicOpen.Res)
(00) 76 // list with 6 fields (SML_Message)
(01) 05 // octet string with 4 bytes:: 01 02 03 04 (transactionId)
(02) 62 // uint8:: 00 (groupNo)
(03) 62 // uint8:: 00 (abortOnError)
(0400) 72 // list with 2 fields (SML_MessageBody)
(0401) 65 // uint32:: 00 00 05 01 (SML_GetProcParameter.Res)
(040200) 73 // list with 3 fields
(040201) 0B // octet string with 11-1 bytes:: 0A 01 4C 4F 47 00 04 4A A2 6D (serverId)
(04020200) 72 // list with 2 fields (SML_TreePath)
(04020201) 0A // octet string with 10-1 bytes:: 01 00 00 02 00 00 // obis code 1.0.0.2.0.0 (device firmware version) + 00 01 00 ??? (path_Entry_1)
(04020202) 03 // octet string with 2 bytes:: 00 02 (path_Entry_2)
(04020300) 73 // list with 3 fields (SML_Tree)
(04020301) 0A // octet string with 10-1 bytes:: 01 00 00 02 00 00 // obis code 1.0.0.2.0.0 (device firmware version) + 00 01 00 ??? (parameterName)
(04020302) 01 // octet string with 0 bytes (parameterValue)
(0402030300) 71 // list with 1 field (List_of_SML_Tree)
(040203030100) 73 // list with 3 fields (SML_Tree)
(040203030101) 03 // octet string with 2 bytes:: 00 02 (parameterName)
(04020303010200) 72 // list with 2 fields (SML_ProcParValue)
(04020303010201) 62 // uint8:: 01 (smlValue)
(04020303010202) 03 // octet string with 2 bytes:: 30 31 // content (byte-List Octet String)
(040203030103) 01 // octet string with 0 bytes (List_of_SML_Tree)
(05) 63 // uint16:: 08 B2 (crc16)
(06) 00 // end of endOfSmlMsg (SML_GetProcParameter.Res)
(00) 76 // list with 6 fields (SML_Message)
(01) 05 // octet string with 4 bytes:: 01 02 03 04 (transactionId)
(02) 62 // uint8:: 00 (groupNo)
(03) 62 // uint8:: 00 (abortOnError)
(0400) 72 // list with 2 fields (SML_MessageBody)
(0401) 65 // uint32_t:: 00 00 02 01 (SML_PublicClose.Res)
(040200) 71 // list with 1 field
(040201) 01 // octet string with 0 bytes (SML_Signature)
(05) 63 // uint16:: BB B5 (crc16)
(06) 00 // end of endOfSmlMsg (SML_PublicClose.Res)
00 00 // two padding zeros as specified in Anzahl von Bytes
1B 1B 1B 1B // escape merkmal
1A 02 E6 C4 // 1a XX YY ZZ; Anzahl von Bytes; Prüfsumme MSB, LSB (SML CRC)
0A 9A // HDLC fcs (CRC)
7E // HDLC end
Content :3031