#include "HDLC.h"

REGISTER_DEBUG(HDLC);

/* 16bit low and high bytes copier */
#define low(x)    ((x) & 0xFF)
#define high(x)   (((x)>>8) & 0xFF)

#define MAX_FRAME_LENGTH 128

HDLC::HDLC(PinName TX, PinName RX, PinName dir): _serial(TX, RX), _dir(dir){

	_serial.attach(callback(this, &HDLC::received_char), Serial::RxIrq);

	_serial.baud(921600);

	// low	- receive
	// high - send
	_dir = 0;
}

void HDLC::baud(int baud){
	_serial.baud(baud);
}

/* Wrap given data in HDLC frame and send it out byte at a time*/
bool HDLC::sendFrame(const uint8_t* frame_buffer, size_t frame_length) {

	if (frame_length > MAX_FRAME_LENGTH) {
    return false;
  }

  uint8_t data;
  uint16_t fcs = CRC16_CCITT_INIT_VAL;

  sendChar(FRAME_BOUNDARY_OCTET);

  while (frame_length)
  {
    data = *frame_buffer++;
    fcs = crcCcittUpdate(fcs, data);
    if ((data == CONTROL_ESCAPE_OCTET) || (data == FRAME_BOUNDARY_OCTET))
    {
      sendChar(CONTROL_ESCAPE_OCTET);
      data ^= INVERT_OCTET;
    }
    sendChar(data);
    --frame_length;
  }
  data = low(fcs);
  if ((data == CONTROL_ESCAPE_OCTET) || (data == FRAME_BOUNDARY_OCTET))
  {
    sendChar(CONTROL_ESCAPE_OCTET);
    data ^= INVERT_OCTET;
  }
  sendChar(data);
  data = high(fcs);
  if ((data == CONTROL_ESCAPE_OCTET) || (data == FRAME_BOUNDARY_OCTET))
  {
    sendChar(CONTROL_ESCAPE_OCTET);
    data ^= INVERT_OCTET;
  }
  sendChar(data);
  sendChar(FRAME_BOUNDARY_OCTET);

  __ERROR("*******\n");

  return true;
}

void HDLC::sendChar(uint8_t data){
	__ERROR("0x%02X\n", data);
}

uint16_t HDLC::crcCcittUpdate(uint16_t crc, uint8_t data){
  data ^= low(crc);
  data ^= data << 4;

  return (
          ( ((uint16_t)data << 8) | high(crc) ) ^ ((uint8_t)data >> 4) ^ ((uint16_t)data << 3)
  );
}


void HDLC::received_char(){


}

