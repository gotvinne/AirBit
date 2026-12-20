#include "pid.h"
#include "../../utilities.h"
#include "../BlackBoard/imu.h"
#include "../BlackBoard/servo.h"
#include "../flightController.h"
#include "controlLoop.h"
#include "receiver.h"

// Throttle:
constexpr uint8_t ARMED_THROTTLE = 5;
constexpr float THROTTLE_GAIN = 2.55f;
constexpr int TAKEOFF_THROTTLE = 60;

constexpr float MAX_DT_S = 0.05f;

// Tuning:
constexpr float KP_PITCH_ROLL = 0.07f;
constexpr float KD_PITCH_ROLL = 0.025f;
constexpr float KI_PITCH_ROLL = 0.0f;

constexpr float KP_YAW_RATE = 0.35f;
constexpr float KI_YAW_RATE = 0.5f;
// Hand controller sends yaw in {-30, 0, 30}; scale to a 90 deg/s setpoint.
constexpr float YAW_RATE_PER_UNIT = 3.0f;

// Anti-windup:
constexpr float I_LIMIT = 150;
constexpr float YAW_I_LIMIT = 40;

// CMD Limits:
constexpr float PITCH_ROLL_CMD_LIMIT = 127.0f;
constexpr float YAW_CMD_LIMIT = 60.0f;

// Time tracking variables for PID controller
static float epSum = 0;
static float erSum = 0;
static float eyRateSum = 0;
static CODAL_TIMESTAMP lastTimeUs = 0;
static bool hasLastTime = false;

static PIDOutput PIDCalculate() {
  const CODAL_TIMESTAMP nowUs = system_timer_current_time_us();

  float dt = 0.0f;
  if (hasLastTime) {
    dt = (nowUs - lastTimeUs) / 1000000.0f;
    if (dt > MAX_DT_S) {
      dt = 0.0f;
    }
  }
  lastTimeUs = nowUs;
  hasLastTime = true;

  float ep = GetDronePitch() - GetComplementaryPitch();
  float er = GetDroneRoll() - GetComplementaryRoll();
  float eyRate = GetDroneYaw() * YAW_RATE_PER_UNIT - GetYawRate();

  if (GetDroneThrottle() < TAKEOFF_THROTTLE) {
    epSum = 0;
    erSum = 0;
    eyRateSum = 0;
  } else {
    epSum += ep * dt;
    epSum = Clamp(epSum, -I_LIMIT, I_LIMIT);
    erSum += er * dt;
    erSum = Clamp(erSum, -I_LIMIT, I_LIMIT);
    eyRateSum += eyRate * dt;
    eyRateSum = Clamp(eyRateSum, -YAW_I_LIMIT, YAW_I_LIMIT);
  }

  // u = Kp * ex + Ki * integral(ex) + Kd * derivative(ex)
  const float pitchCmd = KP_PITCH_ROLL * ep + KI_PITCH_ROLL * epSum -
                         KD_PITCH_ROLL * GetPitchRate();
  const float rollCmd = KP_PITCH_ROLL * er + KI_PITCH_ROLL * erSum -
                        KD_PITCH_ROLL * GetRollRate();
  const float yawCmd = KP_YAW_RATE * eyRate + KI_YAW_RATE * eyRateSum;

  return {Clamp(pitchCmd, -PITCH_ROLL_CMD_LIMIT, PITCH_ROLL_CMD_LIMIT),
          Clamp(rollCmd, -PITCH_ROLL_CMD_LIMIT, PITCH_ROLL_CMD_LIMIT),
          Clamp(yawCmd, -YAW_CMD_LIMIT, YAW_CMD_LIMIT)};
}

static void motorMixing(float throttle, float yaw, float pitch, float roll) {
  // Motor mixing algorithm for quadcopter in X configuration

  // FRONT:
  UpdatePropellerActuation(MotorIndex::CCW1,
                           throttle + yaw + pitch - roll); // right motor (CCW)
  UpdatePropellerActuation(MotorIndex::CW1,
                           throttle - yaw + pitch + roll); // left motor (CW)

  // BACK:
  UpdatePropellerActuation(MotorIndex::CW2,
                           throttle - yaw - pitch - roll); // right motor (CW)
  UpdatePropellerActuation(MotorIndex::CCW2,
                           throttle + yaw - pitch + roll); // left motor (CCW)
  SetPropellerActuation();
}

void SetPIDActuation() {
  const float throttle = GetDroneThrottle() * THROTTLE_GAIN;
  if (throttle <= 0.0f) {
    UpdatePropellerActuationEqual(ARMED_THROTTLE);
  } else {
    PIDOutput pidOutput = PIDCalculate();
    // DebugValue("pitchCmd", pidOutput.pitch);
    // DebugValue("rollCmd", pidOutput.roll);
    motorMixing(throttle, pidOutput.yaw, pidOutput.pitch, pidOutput.roll);
  }
}
