#ifndef HDLC_H_
#define HDLC_H_

#include "ByzanceLogger.h"
#include "byzance_debug.h"

/*
 * Based on https://os.mbed.com/users/bhepp/code/ait_link/
 */


/**
 * @brief HDLC driver
 */
class HDLC
{

public:

  HDLC(PinName TX, PinName RX, PinName dir);

  void baud(int baud);

private:

  void received_char();

  Serial		_serial;
  DigitalOut	_dir;

};
#endif /* HDLC_H_ */
