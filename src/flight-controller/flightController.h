#pragma once
#include <MicroBit.h>
#include <cstdint>

constexpr int NUM_MOTORS = 4;
constexpr uint32_t SUPERVISOR_PERIOD_MS = 100; // 10 Hz

enum class State : uint8_t {
  CALIBRATING,
  ERROR,
  CHARGING,
  LOWBATTERY,
  IDLE,
  ARMED,
};

enum class MotorIndex : uint8_t {
  CCW1, // Upper right motor
  CW1,  // Upper left motor
  CW2,  // Lower right motor
  CCW2  // Lower left motor
};

struct FlightState {
  int altitude;
  State state;
  uint8_t propellerActuation[NUM_MOTORS];
  ManagedString errorMessage;
};

extern MicroBit uBit; // Defined in main.cpp

const State &GetFlightState();

void SetState(State state);

void SetErrorMessage(const ManagedString &message);

void UpdatePropellerActuation(MotorIndex motorIndex, float actuation);

uint8_t *GetPropellerActuation();

void CheckFlightState();

void FlightController();
