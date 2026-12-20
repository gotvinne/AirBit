#include "transmitter.h"
#include "../datagram.h"
#include "buttons.h"
#include "handController.h"
#include "orientation.h"
#include "pins.h"
#include <MicroBit.h>

void TransmitDatagram() {
  ControlDatagram controlDatagram{
    type : DATAGRAM_TYPE,
    pitch : static_cast<int16_t>(GetPitch()),
    roll : static_cast<int16_t>(GetRoll()),
    throttle : static_cast<int16_t>(GetThrottle()),
    yaw : static_cast<int16_t>(GetYaw()),
    armed : static_cast<uint8_t>(IsArmed() ? 1 : 0),
  };

  uBit.radio.datagram.send(reinterpret_cast<uint8_t *>(&controlDatagram),
                           sizeof(controlDatagram));
}
