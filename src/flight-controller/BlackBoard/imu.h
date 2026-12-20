#pragma once

#include <MicroBit.h>
#include <cstdint>

struct IMUOffsets {
  float accX;
  float accY;
  float accZ;

  float gyroX;
  float gyroY;
  float gyroZ;
};

struct IMUMeasurements {
  float pitch;
  float roll;

  float pitchRate;
  float rollRate;
  float yawRate;
};

struct IMUState {
  bool isAvailable;
  IMUMeasurements imu;
  IMUOffsets offsets;
};

void InitIMU();
void UpdateIMUMeasurements();
float GetRollRate();
float GetPitchRate();
float GetYawRate();
float GetComplementaryRoll();
float GetComplementaryPitch();
bool IsIMUAvailable();
