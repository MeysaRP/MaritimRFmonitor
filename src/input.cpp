#include <Arduino.h>
#include "input.h"

namespace {
const size_t UKURAN_BUFFER_SERIAL = 64;
char bufferSerial[UKURAN_BUFFER_SERIAL];
size_t indeksBuffer = 0;
bool bufferMeluap = false;
}

String bacaStatus() {
    while (Serial.available() > 0) {
        char karakter = static_cast<char>(Serial.read());

        // Abaikan carriage return agar kompatibel dengan akhiran baris \r\n maupun \n
        if (karakter == '\r') {
            continue;
        }

        if (karakter == '\n') {
            if (bufferMeluap) {
                indeksBuffer = 0;
                bufferMeluap = false;
                Serial.println("Data terlalu panjang, diabaikan.");
                return "";
            }

            bufferSerial[indeksBuffer] = '\0';
            indeksBuffer = 0;

            String status(bufferSerial);
            status.trim();
            return status;
        }

        if (!bufferMeluap) {
            if (indeksBuffer < UKURAN_BUFFER_SERIAL - 1) {
                bufferSerial[indeksBuffer++] = karakter;
            } else {
                // Tandai overflow dan tunggu sampai '\n' agar sisa karakter tidak dianggap data baru
                bufferMeluap = true;
            }
        }
    }

    return "";
}