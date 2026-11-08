#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

enum class BatteryLevel : uint8_t {
  FULL = 0,
  MEDIUMFULL = 1,
  MEDIUMLOW = 2,
  LOW = 3,
  EMPTY = 4
};

struct BatteryState {
  BatteryLevel batteryLevel;
  bool isCharging;
  bool
      debugging; // When micro-USB is connected, the algorithm detects charging.
                 // Flag to override this behavior for debugging purposes.
};

const BatteryState &GetBatteryState();

void InitBatteryInfo();

void SetBatteryInfo();