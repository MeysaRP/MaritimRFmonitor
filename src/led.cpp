#include "led.h"

StatusLED indikatorLED(StatusJamming status) {
    switch (status) {
        case NORMAL:
            return {true, false, false};

        case CONSTANT_JAMMING:
            return {false, true, false};

        case PERIODIC_JAMMING:
            return {false, false, true};

        default:
            return {false, false, false};
    }
}

StatusLED indikatorLED(int status) {
    switch (status) {
        case 0:
            return indikatorLED(NORMAL);

        case 1:
            return indikatorLED(CONSTANT_JAMMING);

        case 2:
            return indikatorLED(PERIODIC_JAMMING);

        default:
            return indikatorLED(STATUS_TIDAK_DIKENAL);
    }
}