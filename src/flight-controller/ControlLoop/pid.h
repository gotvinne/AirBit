#pragma once
#include <cstdint>

struct PIDOutput {
  float pitch;
  float roll;
  float yaw;
};

void SetPIDActuation();