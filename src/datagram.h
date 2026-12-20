#pragma once
#include <cstdint>

constexpr uint8_t DATAGRAM_TYPE = 0x10;
constexpr int DATAGRAM_SIZE = 32;

struct __attribute__((packed)) ControlDatagram {
  uint8_t type; // DATAGRAM_TYPE
  int16_t pitch;
  int16_t roll;
  int16_t throttle;
  int16_t yaw;
  uint8_t armed;
};

static_assert(sizeof(ControlDatagram) <= DATAGRAM_SIZE,
              "ControlDatagram must fit in one radio datagram");
