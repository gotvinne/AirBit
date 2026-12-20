#include "battery.h"
#include "../flightController.h"
#include <algorithm>
#include <cmath>

constexpr double BATTERY_FACTOR = 5.94; // conversion from ADC reading to mV
constexpr int UPPER_BATTERY_MV = 4200;
constexpr int LOWER_BATTERY_MV = 3400;
constexpr double ALPHA = 0.7; // Smoothing factor [0,1]
constexpr int CHARGING_THRESHOLD = 750;

int batteryMilliVolt = 3800;
static BatteryState batteryState{
  batteryLevel : BatteryLevel::MEDIUMLOW,
  isCharging : false,
  debugging : true,
};

static int readBatteryMilliVolt() {
  int p0 = uBit.io.P0.getAnalogValue();
  batteryState.isCharging = p0 >= CHARGING_THRESHOLD;
  if (batteryState.isCharging && !batteryState.debugging) {
    SetState(State::CHARGING);
  }
  return p0 * BATTERY_FACTOR;
}

static double smoothMeasurement(int x) {
  // using Exponential moving average: (low pass filter)
  // y_n = alpha * x + (1-alpha) * y_(n-1)
  return std::round(ALPHA * x + ((1 - ALPHA) * batteryMilliVolt));
}

static BatteryLevel milliVoltToBatteryLevel(int batteryMilliVolt) {
  int clampedMilliVolt =
      std::max(LOWER_BATTERY_MV, std::min(UPPER_BATTERY_MV, batteryMilliVolt));
  int level = 21 - clampedMilliVolt / 200;
  return static_cast<BatteryLevel>(level);
}

const BatteryState &GetBatteryState() { return batteryState; }

void SetBatteryInfo() {
  double meas = readBatteryMilliVolt();
  batteryMilliVolt = smoothMeasurement(meas);
  batteryState.batteryLevel = milliVoltToBatteryLevel(batteryMilliVolt);
}

/*
 * Calibrating battery
 */
void InitBatteryInfo() {
  double meas;
  for (int i = 0; i < 5; i++) {
    meas = readBatteryMilliVolt();
    batteryMilliVolt = smoothMeasurement(meas);
    batteryState.batteryLevel = milliVoltToBatteryLevel(batteryMilliVolt);
  }
  // If the measurement is 0 after calibration, battery is not connected
  if (meas == 0) {
    SetState(State::ERROR);
    SetErrorMessage("BAT");
  }
}