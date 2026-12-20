#pragma once
#include <MicroBit.h>

extern MicroBit uBit; // Defined in main.cpp

constexpr int DATAGRAM_FREQUENCY_HZ = 50;
constexpr int DATAGRAM_PERIOD_MS = 1000 / DATAGRAM_FREQUENCY_HZ;

constexpr int DISPLAY_FREQUENCY_HZ = 10;
constexpr int LOOPS_PER_DISPLAY_UPDATE =
    DATAGRAM_FREQUENCY_HZ / DISPLAY_FREQUENCY_HZ;

void HandController();
