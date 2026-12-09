#ifndef INPUT_H
#define INPUT_H

#include <cstddef>
#include "output.h"

#ifdef ARDUINO
#include <Arduino.h>
#endif

const size_t UKURAN_BUFFER_SERIAL = 64;

enum HasilBufferSerial {
    BARIS_BELUM_SELESAI,
    BARIS_SELESAI,
    BARIS_OVERFLOW
};

struct BufferSerialInput {
    char data[UKURAN_BUFFER_SERIAL];
    size_t indeks;
    bool meluap;
};

void resetBufferSerial(BufferSerialInput& buffer);
HasilBufferSerial prosesKarakterSerial(
    BufferSerialInput& buffer,
    char karakter,
    char* hasilBaris,
    size_t kapasitasHasil
);

bool adalahLabelValid(const char* label);
StatusJamming parseLabelStatus(const char* label);

#ifdef ARDUINO
String bacaStatus();
#endif

#endif
