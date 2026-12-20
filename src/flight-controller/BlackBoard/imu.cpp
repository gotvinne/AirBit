#include "imu.h"
#include "../flightController.h"
#include "../utilities.h"
#include "I2C.h"
#include <cmath>

constexpr uint16_t IMU_REG_ADDR = 208; // (104 << 1) 8-bit SLAVE ADDRESS

// IMU register addresses:
constexpr uint8_t WHO_AM_I = 0x75;
constexpr uint8_t PWR_MGMT_1 = 0x6B;
constexpr uint8_t PWR_MGMT_1_RESET = 0x80;
constexpr uint8_t PWR_MGMT_1_WAKE = 0x01;
constexpr uint8_t SAMPLE_RATE_REG = 0x19;
constexpr uint8_t GYRO_CONFIG = 0x1B;
constexpr uint8_t ACCEL_CONFIG = 0x1C;
constexpr uint8_t ACCEL_LOW_PASS_FILTER = 0x1D;
constexpr uint8_t GYRO_LOW_PASS_FILTER = 0x1A;

// Register values:
constexpr uint8_t GYRO_XOUT = 0x43; // 67
constexpr uint8_t GYRO_YOUT = 0x45; // 69
constexpr uint8_t GYRO_ZOUT = 0x47; // 71
constexpr uint8_t ACCEL_XOUT = 0x3D;
constexpr uint8_t ACCEL_YOUT = 0x3B;
constexpr uint8_t ACCEL_ZOUT = 0x3F;
constexpr uint8_t GYRO_CONFIG_VALUE =
    0x18; // sets gyro full scale range to ±2000°/s
constexpr uint8_t GYRO_LOW_PASS_FILTER_VALUE = 0x05;
constexpr uint8_t ACCEL_LOW_PASS_FILTER_VALUE = 0x06;

constexpr float GYRO_SCALE_2000_DPS =
    16.4f; // LSB scale factor for ±2000°/s full scale range
constexpr float ACCEL_SCALE_2G =
    16384.0f; // This is the number of counts per g.
constexpr float RAD_TO_DEG = 180.0f / 3.141592653589793f;
constexpr int IMU_CALIBRATION_SAMPLES = 100;

// Complementary filter
// tau = ALPHA * dt / (1 - ALPHA) ~ 0.2 s at 250 Hz. Lower values let motor
// vibration on the accelerometer leak straight into the angle estimate.
constexpr float ALPHA = 0.98f;
static float rollAcc = 0.0f;
static float pitchAcc = 0.0f;
// NB! Microsecond resolution: at 250 Hz the period is only 4 ms, so millisecond
// timestamps would give up to 25% error in dt.
static CODAL_TIMESTAMP lastTimeUs = 0;
static bool hasLastTime = false;

static IMUState imuState{
  isAvailable : false,
  imu : {0, 0, 0, 0, 0},
  offsets : {0, 0, 0, 0, 0, 0},
};

static bool writeRegister(uint8_t reg, uint8_t value) {
  return uBit.i2c.writeRegister(IMU_REG_ADDR, reg, value) != 0;
}

static bool readRegister(uint8_t reg, uint8_t &value) {
  return uBit.i2c.readRegister(IMU_REG_ADDR, reg, &value, 1) != 0;
}

static int16_t readImuReg(uint8_t reg) {
  uint8_t data[2] = {0, 0};
  if (uBit.i2c.readRegister(IMU_REG_ADDR, reg, data, 2) != 0) {
    return 0;
  }

  return static_cast<int16_t>((static_cast<uint16_t>(data[0]) << 8) |
                              static_cast<uint16_t>(data[1]));
}

static void calibrateImuOffsets() {
  int gyroXSum = 0;
  int gyroYSum = 0;
  int gyroZSum = 0;
  int accXCounts = 0;
  int accYCounts = 0;
  int accZCounts = 0;

  for (int i = 0; i < IMU_CALIBRATION_SAMPLES; i++) {
    gyroXSum += readImuReg(GYRO_XOUT);
    gyroYSum += readImuReg(GYRO_YOUT);
    gyroZSum += readImuReg(GYRO_ZOUT);
    accXCounts += readImuReg(ACCEL_XOUT);
    accYCounts += readImuReg(ACCEL_YOUT);
    accZCounts += readImuReg(ACCEL_ZOUT);
    uBit.sleep(5);
  }

  imuState.offsets.gyroX = gyroXSum / IMU_CALIBRATION_SAMPLES;
  imuState.offsets.gyroY = gyroYSum / IMU_CALIBRATION_SAMPLES;
  imuState.offsets.gyroZ = gyroZSum / IMU_CALIBRATION_SAMPLES;
  imuState.offsets.accX = accXCounts / IMU_CALIBRATION_SAMPLES;
  imuState.offsets.accY = accYCounts / IMU_CALIBRATION_SAMPLES;
  imuState.offsets.accZ = (accZCounts / IMU_CALIBRATION_SAMPLES) -
                          ACCEL_SCALE_2G; // Calibraite to 1g.
}

static void updateGyro() {
  const float rawPitchDps =
      static_cast<float>(readImuReg(GYRO_XOUT) - imuState.offsets.gyroX);
  const float rawRollDps =
      static_cast<float>(readImuReg(GYRO_YOUT) - imuState.offsets.gyroY);
  const float rawYawDps =
      static_cast<float>(readImuReg(GYRO_ZOUT) - imuState.offsets.gyroZ);
  imuState.imu.pitchRate = rawPitchDps / GYRO_SCALE_2000_DPS;
  imuState.imu.rollRate = rawRollDps / GYRO_SCALE_2000_DPS;
  imuState.imu.yawRate = rawYawDps / GYRO_SCALE_2000_DPS;

  // DebugValue("pitchRate", static_cast<int>(imuState.imu.pitchRate));
  // DebugValue("rollRate", static_cast<int>(imuState.imu.rollRate));
  // DebugValue("yawRate", static_cast<int>(imuState.imu.yawRate));
}

static void updateAccelerometer() {
  // ax, ay and az are calculated in g's, where 1g = 9.81 m/s^2.
  // Expected measurements are approximately ax=0, ay=0, az=1g when the drone is
  // level and stationary.
  const float ax = static_cast<float>(
      (readImuReg(ACCEL_XOUT) - imuState.offsets.accX) / ACCEL_SCALE_2G);
  const float ay = static_cast<float>(
      (readImuReg(ACCEL_YOUT) - imuState.offsets.accY) / ACCEL_SCALE_2G);
  const float az = static_cast<float>(
      (readImuReg(ACCEL_ZOUT) - imuState.offsets.accZ) / ACCEL_SCALE_2G);

  rollAcc = atan2(-ay, az) * RAD_TO_DEG;
  pitchAcc = asin(Clamp(ax, -1.0f, 1.0f)) * RAD_TO_DEG; // ax is measured in g.

  // DebugValue("rollAcc", rollAcc);
  // DebugValue("pitchAcc", pitchAcc);
}

static void printAccelerometerMeas(float ax, float ay, float az) {
  int ax_mg = static_cast<int>(ax * 1000.0f);
  int ay_mg = static_cast<int>(ay * 1000.0f);
  int az_mg = static_cast<int>(az * 1000.0f);

  DebugValue("ax_mg", ax_mg);
  DebugValue("ay_mg", ay_mg);
  DebugValue("az_mg", az_mg);
}

static void complementaryFilter() {
  const CODAL_TIMESTAMP nowUs = system_timer_current_time_us();

  // First sample: no previous timestamp, so don't integrate the gyro.
  const float dt =
      hasLastTime ? (nowUs - lastTimeUs) / 1000000.0f : 0.0f; // us -> seconds

  imuState.imu.roll =
      ALPHA * (imuState.imu.roll + GetRollRate() * dt) + (1 - ALPHA) * rollAcc;
  imuState.imu.pitch = ALPHA * (imuState.imu.pitch + GetPitchRate() * dt) +
                       (1 - ALPHA) * pitchAcc;

  lastTimeUs = nowUs;
  hasLastTime = true;

  // DebugValue("roll", imuState.imu.roll);
  // DebugValue("pitch", imuState.imu.pitch);
}

void InitIMU() {
  if (writeRegister(PWR_MGMT_1, PWR_MGMT_1_RESET)) {
    SetState(State::ERROR);
    SetErrorMessage("IMU 0");
    return;
  }

  uBit.sleep(100);
  uint8_t whoami = 0;
  readRegister(WHO_AM_I, whoami);

  if (whoami == 0) {
    SetState(State::ERROR);
    SetErrorMessage("IMU 1");
    return;
  }

  if (writeRegister(PWR_MGMT_1, PWR_MGMT_1_WAKE) ||
      // 1 kHz / (1 + 3) = 250 Hz, matching the control loop. 0x07 gave 125 Hz,
      // so every other loop iteration read a stale sample.
      writeRegister(SAMPLE_RATE_REG, 0x03) ||
      writeRegister(GYRO_LOW_PASS_FILTER, GYRO_LOW_PASS_FILTER_VALUE) ||
      writeRegister(GYRO_CONFIG, GYRO_CONFIG_VALUE) ||
      writeRegister(ACCEL_CONFIG, 0x00) ||
      writeRegister(ACCEL_LOW_PASS_FILTER, ACCEL_LOW_PASS_FILTER_VALUE)) {
    SetState(State::ERROR);
    SetErrorMessage("IMU 2");
    return;
  }

  uBit.display.print("C"); // Calibrating IMU
  calibrateImuOffsets();
  imuState.isAvailable = true;
}

void UpdateIMUMeasurements() {
  if (!imuState.isAvailable) {
    return;
  }
  updateGyro();
  updateAccelerometer();
  complementaryFilter();
}

float GetRollRate() { return imuState.imu.rollRate; }
float GetPitchRate() { return imuState.imu.pitchRate; }
float GetYawRate() { return imuState.imu.yawRate; }
float GetComplementaryRoll() { return imuState.imu.roll; }
float GetComplementaryPitch() { return imuState.imu.pitch; }

bool IsIMUAvailable() { return imuState.isAvailable; }
