#include "flightController.h"
#include "../utilities.h"
#include "BlackBoard/I2C.h"
#include "BlackBoard/battery.h"
#include "BlackBoard/imu.h"
#include "BlackBoard/servo.h"
#include "ControlLoop/controlLoop.h"
#include "ControlLoop/receiver.h"
#include "view.h"

static FlightState flightState{
  altitude : 0,
  state : State::CALIBRATING,
  propellerActuation : {0, 0, 0, 0}, // ccw1_v, cw1_v, cw2_v, ccw2_v
  errorMessage : "",
};

static void initFlightController() {
  InitBatteryInfo();
  if (flightState.state == State::ERROR) {
    return;
  }
  InitI2C(); // NB! I2C must be initialized before the servo controller, as the
             // servo controller relies on I2C communication.
  if (flightState.state == State::ERROR) {
    return;
  }
  InitServo();
  if (flightState.state == State::ERROR) {
    return;
  }
  InitIMU();
  if (flightState.state == State::ERROR) {
    return;
  }
}

const State &GetFlightState() { return flightState.state; }

void UpdatePropellerActuation(MotorIndex motorIndex, float actuation) {
  flightState.propellerActuation[static_cast<uint8_t>(motorIndex)] =
      static_cast<uint8_t>(Clamp(actuation, 0.0f, 255.0f) + 0.5f);
}

uint8_t *GetPropellerActuation() { return flightState.propellerActuation; }

void SetState(State state) { flightState.state = state; }

void SetErrorMessage(const ManagedString &message) {
  flightState.errorMessage = message;
}

void CheckFlightState() {
  if (flightState.state == State::ARMED) {
    SetState(IsDroneArmed() ? State::ARMED : State::IDLE);
    return;
  }
  const BatteryState &batteryState = GetBatteryState();
  if (batteryState.isCharging &&
      !batteryState.debugging) { // If the battery is charging, set the
                                 // state to CHARGING again
    SetState(State::CHARGING);
    return;
  }
  if ((batteryState.batteryLevel == BatteryLevel::EMPTY ||
       batteryState.batteryLevel == BatteryLevel::LOW) &&
      !batteryState.debugging) {
    SetState(State::LOWBATTERY);
    return;
  } else {
    SetState(IsDroneArmed() ? State::ARMED : State::IDLE);
  }
}

void FlightController() {
  initFlightController();
  if (flightState.state == State::ERROR) {
    while (true) {
      uBit.display.scroll(flightState.errorMessage);
      uBit.sleep(1000);
    }
    return;
  }
  SetState(State::IDLE);

  StartControlLoop();

  while (true) {
    SetBatteryInfo();
    CheckFlightState();

    switch (flightState.state) {
    case State::ARMED:
    case State::IDLE:
      UpdateViewIdle();
      break;
    case State::LOWBATTERY:
      UpdateViewBatteryLow();
      break;
    case State::CHARGING:
      UpdateViewCharging();
      break;
    default:
      break; // CALIBRATING or ERROR: the control loop keeps motors at 0.
    }

    uBit.sleep(SUPERVISOR_PERIOD_MS);
  }
}