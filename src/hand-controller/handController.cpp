#include "handController.h"
#include "../datagram.h"

static_assert(DATAGRAM_FREQUENCY_HZ % DISPLAY_FREQUENCY_HZ == 0,
              "Display rate must evenly divide the datagram rate");

void HandController() {
  SetBtnsHandlers();
  SetP1High();
  uBit.display.print("C"); // Calibrating
  CalibrateHandAccelerometer();

  int loopsSinceDisplayUpdate = 0;
  while (true) {
    SetOrientation();
    CheckPanic();
    ReadPins();
    TransmittData();

    if (++loopsSinceDisplayUpdate == LOOPS_PER_DISPLAY_UPDATE) {
      UpdateDisplay();
      loopsSinceDisplayUpdate = 0;
    }

    uBit.sleep(DATAGRAM_PERIOD_MS);
  }
}
