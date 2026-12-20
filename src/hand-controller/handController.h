#include "buttons.h"
#include "orientation.h"
#include "pins.h"
#include "transmitter.h"
#include "view.h"
#include <MicroBit.h>

#ifndef HAND_CONTROLLER_H
#define HAND_CONTROLLER_H

#define MICROBIT_UBIT_AS_STATIC_OBJECT

#ifdef MICROBIT_UBIT_AS_STATIC_OBJECT
extern MicroBit uBit; // Target the same uBit as in main.cpp
#else
extern MicroBit &uBit;
#endif

constexpr int DATAGRAM_FREQUENCY_HZ = 50;
constexpr int DATAGRAM_PERIOD_MS = 1000 / DATAGRAM_FREQUENCY_HZ;

constexpr int DISPLAY_FREQUENCY_HZ = 10;
constexpr int LOOPS_PER_DISPLAY_UPDATE =
    DATAGRAM_FREQUENCY_HZ / DISPLAY_FREQUENCY_HZ;

void HandController();

#endif
