#include "controlLoop.h"
#include "../BlackBoard/imu.h"
#include "../BlackBoard/servo.h"
#include "../flightController.h"
#include "pid.h"
#include "receiver.h"

constexpr uint32_t CONTROL_FREQUENCY_HZ = 250;
constexpr uint32_t CONTROL_PERIOD_US = 1000000 / CONTROL_FREQUENCY_HZ;
constexpr uint16_t CONTROL_LOOP_EVT_ID =
    9000; // Use id [3030, 64000] to not collide with internal fibers
constexpr uint16_t CONTROL_LOOP_EVT_TICK = 1;

static void controlLoop() {
  system_timer_event_every_us(CONTROL_PERIOD_US, CONTROL_LOOP_EVT_ID,
                              CONTROL_LOOP_EVT_TICK);

  while (true) {
    fiber_wait_for_event(CONTROL_LOOP_EVT_ID, CONTROL_LOOP_EVT_TICK);

    ReadRadioQueue();
    UpdateIMUMeasurements();
    if (GetFlightState() == State::ARMED && IsDroneArmed()) {
      SetPIDActuation();
    } else {
      UpdatePropellerActuationEqual(0);
    }
  }
}

void StartControlLoop() { create_fiber(controlLoop); }

void UpdatePropellerActuationEqual(uint8_t actuation) {
  for (int i = 0; i < NUM_MOTORS; ++i) {
    UpdatePropellerActuation(static_cast<MotorIndex>(i), actuation);
  }
  SetPropellerActuation();
}
