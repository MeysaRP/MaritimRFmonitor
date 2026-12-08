#ifndef LED_H
#define LED_H

#include "output.h"

struct StatusLED {
    bool hijau;
    bool merah;
    bool kuning;
};

StatusLED indikatorLED(StatusJamming status);
StatusLED indikatorLED(int status);

#endif