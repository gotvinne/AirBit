#include "receiver.h"
#include "../../datagram.h"
#include "../flightController.h"

constexpr CODAL_TIMESTAMP LINK_TIMEOUT_US = 200000;
static uint8_t datagram[32];

// Control variables
static int pitch = 0;
static int roll = 0;
static int throttle = 0;
static int yaw = 0;
static bool armed = false;

static CODAL_TIMESTAMP lastDatagramUs = 0;
static bool hasReceivedDatagram = false;

static bool recvControlDatagram() {
  const int length = uBit.radio.datagram.recv(datagram, sizeof(datagram));
  if (length <= 0) {
    return false; // if datagram is empty
  }

  if (length != sizeof(ControlDatagram) || datagram[0] != DATAGRAM_TYPE) {
    return true;
  }

  ControlDatagram controlDatagram;
  memcpy(&controlDatagram, datagram, sizeof(controlDatagram));
  pitch = controlDatagram.pitch;
  roll = controlDatagram.roll;
  throttle = controlDatagram.throttle;
  yaw = controlDatagram.yaw;
  armed = controlDatagram.armed != 0;

  lastDatagramUs = system_timer_current_time_us();
  hasReceivedDatagram = true;
  return true;
}

static bool isRadioLinkAlive() {
  return hasReceivedDatagram &&
         system_timer_current_time_us() - lastDatagramUs <= LINK_TIMEOUT_US;
}

void ReadRadioQueue() {
  while (recvControlDatagram()) { // Using newest datagram
  }
}

bool IsDroneArmed() { return armed && isRadioLinkAlive(); }
int GetDroneThrottle() { return throttle; }
int GetDroneRoll() { return roll; }
int GetDronePitch() { return pitch; }
int GetDroneYaw() { return yaw; }
