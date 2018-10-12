/************************************************
 *
 * HDLC-UI (BROADCAST)
 *
 ************************************************/
// PC -> ELECTROMETER 
[00] 7E // start flag
[01] A0 // frame format build MSB
[02] 09 // frame format build LSB
[03] FE // dest_addr << 1         // (0x7F)
[04] 03 // prot_sel  << 1 | 0x01  // (0x03=11); prot_sel = 0x01 // Usage as SYM over HDLCTLS and therein SML/COSEM
[05] 02 // src_addr  << 1         // (0x01)
[06] 03 // prot_sel  << 1 | 0x01  // (0x03=11); prot_sel = 0x01 // Usage as SYM over HDLCTLS and therein SML/COSEM
[07] 13 // 0b0001 0011  // ŘÍDICÍ POLE (NEČÍSLOVANÝ RÁMEC) 000; P/F = 1; 0011 === NEČÍSLOVANÉ INFORMACE UI (typ příkaz i odezva)===
[08] 84 // HCS LSB = http://www.zorc.breitbandkatze.de/crc.html (16, 1021, FFFF, FFFF, OK, OK, %A0%09%FE%03%02%03%13) = 0x2A84
[09] 2A // HCS MSB
[10] 7E // stop flag

// ELECTROMETER -> PC   
[00] 7E // start flag
[01] A0 // frame format build MSB
[02] 2B // frame format build MSB
[03] 02 // dst_addr  << 1         // (0x01)
[04] 03 // prot_sel  << 1 | 0x01  // (0x03=11); prot_sel = 0x01 // Usage as SYM over HDLCTLS and therein SML/COSEM
[05] AC // src_addr  << 1         // (0x56)
[06] 03 // prot_sel  << 1 | 0x01  // (0x03=11); prot_sel = 0x01 // Usage as SYM over HDLCTLS and therein SML/COSEM
[07] 13 // 0b0001 0011  // ŘÍDICÍ POLE (NEČÍSLOVANÝ RÁMEC) 000; P/F = 1; 0011 === NEČÍSLOVANÉ INFORMACE UI (typ příkaz i odezva)===
[08] E8 // HCS LSB = http://www.zorc.breitbandkatze.de/crc.html (16, 1021, FFFF, FFFF, OK, OK, %A0%2B%02%03%AC%03%13) = 0x50E8
[09] 50 // HCS MSB
[T7] 56 // HDLC ADDRESS (to samé, co v bytu 05 před posunem)
[T7] 00 // index for the time slot
[T7] 0A 01 4C 4F 47 00 04 4A A2 6C 00 00 00 00 // service id (Server-ID) - 10b + 00 00 00 00 - 4b (dohromady 14) - table 7  LMN subscriber identification
[T7] 0A 01 4C 4F 47 00 04 4A A2 6C 00 00 00 00 // service id (Server-ID) - 10b + 00 00 00 00 - 4b (dohromady 14) - table 7  Sensor identification
[T7] 00 // RESERVED
[WW] 00 // asi vždy nula
[XX] F9 // HDLC MSB
[YY] 6C // HDLC LSB
[ZZ] 7E // stop flag


/************************************************
 *
 * Device firmware version (Hex/Ascii)
 *
 ************************************************/

// PC -> ELECTROMETER 
[00] 7E // start flag
[01] A0 // frame format build MSB
[02] 09 // frame format build LSB
[03] 78 // dest_addr << 1         // (0x3C)
[04] 0D // prot_sel  << 1 | 0x01  // (0x0D=1101); prot_sel = 0b110 = 0x06 // Usage as SYM over HDLC
[05] 02 // src_addr  << 1         // (0x01)
[06] 0D // prot_sel  << 1 | 0x01  // 0x06
[07] 53 // 0b0101 0011  // ŘÍDICÍ POLE (NEČÍSLOVANÝ RÁMEC) 010; P = 1; 0011 === ODPOJIT DISC (typ příkaz)===
[08] 1F // HCS LSB
[09] ED // HCS MSB
[10] 7E // stop flag

// ELECTROMETER -> PC
[00] 7E // start flag
[01] A0 // frame format build MSB
[02] 09 // frame format build LSB
[03] 02 // dest_addr << 1         // (0x01)
[04] 0D // prot_sel  << 1 | 0x01  // (0x0D=1101); prot_sel = 0b110 = 0x06 // Usage as SYM over HDLC
[05] 78 // src_addr << 1          // (0x3C)
[06] 0D // prot_sel  << 1 | 0x01  // (0x0D=1101); prot_sel = 0b110 = 0x06 // Usage as SYM over HDLC
[07] 1F // 0b0001 1111 // ŘÍDICÍ POLE (NEČÍSLOVANÝ RÁMEC) 000, F = 1; 1111 === Režim odpojení DM (typ odezva) ===
[08] 8E // HCS LSB
[09] CF // HCS MSB
[10] 7E // stop flag

// PC -> ELECTROMETER
[00] 7E // start flag
[01] A0 // frame format build MSB
[02] 09 // frame format build LSB
[03] 78 // dest_addr << 1         // (0x3C) 
[04] 03 // prot_sel  << 1 | 0x01  // (0x03=11); prot_sel = 0x01 // Usage as SYM over HDLCTLS and therein SML/COSEM
[05] 02 // src_addr  << 1         // (0x01)
[06] 03 // prot_sel  << 1 | 0x01  // (0x03=11); prot_sel = 0x01 // Usage as SYM over HDLCTLS and therein SML/COSEM
[07] 93 // 0b1001 0011 // ŘÍDICÍ POLE (NEČÍSLOVANÝ RÁMEC) 100; P = 1; 0011 === režim normální odezvy SNRM (typ příkaz) ===
[08] 41 // FCS LSB
[09] 1F // FCS MSB
[10] 7E // stop flag

// ELECTROMETER -> PC
[00] 7E // start flag
[01] A0 // frame format build MSB
[02] 09 // frame format build LSB
[03] 02 // dest_addr << 1         // (0x01)
[04] 03 // prot_sel  << 1 | 0x01  // (0x03=11); prot_sel = 0x01 // Usage as SYM over HDLCTLS and therein SML/COSEM
[05] 78 // src_addr << 1          // (0x3C)
[06] 03 // prot_sel  << 1 | 0x01  // (0x03=11); prot_sel = 0x01 // Usage as SYM over HDLCTLS and therein SML/COSEM
[07] 73 // 0b0111 0011 // ŘÍDICÍ POLE (NEČÍSLOVANÝ RÁMEC) 011; F = 1; 0011 === Nečíslované potvrzení UA (typ odezva) ===
[08] B6 // FCS LSB
[09] 52 // FCS MSB
[10] 7E // stop flag

// PC -> ELECTROMETER
[00] 7E // start flag
[01] A0 // frame format build MSB
[02] 97 // frame format build LSB
[03] 78 // dest_addr << 1         // (0x3C)
[04] 07 // prot_sel  << 1 | 0x01  // (0x07=111); prot_sel = 0x03 // SML/COSEM directly
[05] 02 // src_addr  << 1         // (0x01)
[06] 07 // prot_sel  << 1 | 0x01  // (0x07=111); prot_sel = 0x03 // SML/COSEM directly
[07] 10 // 0b0001 0000 // ŘÍDICÍ POLE (I-FRAME) N(R) = 000; P/F = 1; N(S) = 000; === INFORMATION (příkaz i odezva)===
[08] EE // HCS MSB = http://www.zorc.breitbandkatze.de/crc.html (16, 1021, FFFF, FFFF, OK, OK, %A0%97%78%07%02%07%10) = 0xC2EE
[09] C2 // HCS MSB
[10] === SML REQUEST ===
[XX] 16 // FCS LSB
[YY] 9D // FCS MSB
[ZZ] 7E // stop flag

// ELECTROMETER -> PC
[00] 7E // start flag
[01] A0 // frame format build MSB
[02] 09 // frame format build LSB
[03] 02 // dest_addr << 1         // (0x01)
[04] 07 // prot_sel  << 1 | 0x01  // (0x07=111); prot_sel = 0x03 // SML/COSEM directly
[05] 78 // src_addr << 1          // (0x3C)
[06] 07 // prot_sel  << 1 | 0x01  // (0x07=111); prot_sel = 0x03 // SML/COSEM directly
[07] 35 // 0b0011 0101 // ŘÍDICÍ POLE (S-FRAME) N(R) = 001; P/F = 1; 0101 === RECEIVE NOT READY (RNR) (příkaz i odezva) ===
[08] 08 // FCS LSB
[09] 60 // FCS MSB
[10] 7E // HDLC end

// PC -> ELECTROMETER
[00] 7E // start flag
[01] A0 // frame format build MSB
[02] 09 // frame format build LSB
[03] 78 // dest_addr << 1         // (0x3C)
[04] 07 // prot_sel  << 1 | 0x01  // (0x07=111); prot_sel = 0x03 // SML/COSEM directly
[05] 02 // src_addr  << 1         // (0x01)
[06] 07 // prot_sel  << 1 | 0x01  // (0x07=111); prot_sel = 0x03 // SML/COSEM directly
[07] 31 // 0b0011 0001 // ŘÍDICÍ POLE (S-FRAME) N(R) = 001; P/F = 1; 0001 === RECEIVE READY (RR) (příkaz i odezva) ===
[08] D5 // FCS LSB
[09] 8C // FCS MSB
[10] 7E // HDLC end

// ELECTROMETER -> PC
[00] 7E // start flag
[01] A0 // frame format build MSB
[02] B3 // frame format build LSB
[03] 02 // dest_addr << 1         // (0x01)
[04] 07 // prot_sel  << 1 | 0x01  // (0x07=111); prot_sel = 0x03 // SML/COSEM directly
[05] 78 // src_addr << 1          // (0x3C)
[06] 07 // prot_sel  << 1 | 0x01  // (0x07=111); prot_sel = 0x03 // SML/COSEM directly
[07] 32 // 0b0011 0010 // ŘÍDICÍ POLE (I-FRAME), N(R) = 001; P/F = 1; N(S) = 001 === INFORMATION (příkaz i odezva) ===
[08] CB // HCS LSB = http://www.zorc.breitbandkatze.de/crc.html (16, 1021, FFFF, FFFF, OK, OK, %A0%B3%02%07%78%07%32) = 0xFFCB 
[09] FF // HCS MSB
[10] === SML RESPONSE ===
[XX] 0A // FCS LSB
[YY] 9A // FCS MSB
[ZZ] 7E // stop flag 