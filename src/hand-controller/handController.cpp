#include "handController.h"

void HandController() {
  SetBtnsHandlers();
  SetP1High();
  uBit.display.print("C"); // Calibrating
  CalibrateHandAccelerometer();

  while (true) {
    SetOrientation();
    UpdateDisplay();
    CheckPanic();
    TransmittData();
    ReadPins();

    uBit.sleep(100);
  }
}