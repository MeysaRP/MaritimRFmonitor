#include <cctype>
#include <cstring>
#include "input.h"

namespace {
void rapikanSpasi(const char* sumber, char* tujuan, size_t kapasitas) {
    if (tujuan == nullptr || kapasitas == 0) {
        return;
    }

    if (sumber == nullptr) {
        tujuan[0] = '\0';
        return;
    }

    size_t awal = 0;
    while (sumber[awal] != '\0' && std::isspace(static_cast<unsigned char>(sumber[awal]))) {
        awal++;
    }

    size_t akhir = std::strlen(sumber);
    while (akhir > awal && std::isspace(static_cast<unsigned char>(sumber[akhir - 1]))) {
        akhir--;
    }

    size_t panjang = akhir - awal;
    if (panjang >= kapasitas) {
        panjang = kapasitas - 1;
    }

    if (panjang > 0) {
        std::memcpy(tujuan, sumber + awal, panjang);
    }
    tujuan[panjang] = '\0';
}
}

void resetBufferSerial(BufferSerialInput& buffer) {
    buffer.data[0] = '\0';
    buffer.indeks = 0;
    buffer.meluap = false;
}

HasilBufferSerial prosesKarakterSerial(
    BufferSerialInput& buffer,
    char karakter,
    char* hasilBaris,
    size_t kapasitasHasil
) {
    if (hasilBaris != nullptr && kapasitasHasil > 0) {
        hasilBaris[0] = '\0';
    }

    // Abaikan karakter null dan carriage return agar kompatibel dengan \r\n maupun \n
    if (karakter == '\0' || karakter == '\r') {
        return BARIS_BELUM_SELESAI;
    }

    if (karakter == '\n') {
        if (buffer.meluap) {
            resetBufferSerial(buffer);
            return BARIS_OVERFLOW;
        }

        buffer.data[buffer.indeks] = '\0';
        rapikanSpasi(buffer.data, hasilBaris, kapasitasHasil);
        resetBufferSerial(buffer);
        return BARIS_SELESAI;
    }

    if (!buffer.meluap) {
        if (buffer.indeks < UKURAN_BUFFER_SERIAL - 1) {
            buffer.data[buffer.indeks++] = karakter;
        } else {
            // Tandai overflow dan tunggu '\n' agar sisa karakter tidak dianggap pesan baru
            buffer.meluap = true;
        }
    }

    return BARIS_BELUM_SELESAI;
}

bool adalahLabelValid(const char* label) {
    return parseLabelStatus(label) != STATUS_TIDAK_DIKENAL;
}

StatusJamming parseLabelStatus(const char* label) {
    if (label == nullptr) {
        return STATUS_TIDAK_DIKENAL;
    }

    if (std::strcmp(label, "Normal") == 0) {
        return NORMAL;
    }

    if (std::strcmp(label, "Constant Jamming") == 0) {
        return CONSTANT_JAMMING;
    }

    if (std::strcmp(label, "Periodic Jamming") == 0) {
        return PERIODIC_JAMMING;
    }

    return STATUS_TIDAK_DIKENAL;
}

#ifdef ARDUINO
String bacaStatus() {
    static BufferSerialInput bufferInput = {{0}, 0, false};
    char baris[UKURAN_BUFFER_SERIAL];

    while (Serial.available() > 0) {
        char karakter = static_cast<char>(Serial.read());
        HasilBufferSerial hasil = prosesKarakterSerial(
            bufferInput,
            karakter,
            baris,
            sizeof(baris)
        );

        if (hasil == BARIS_OVERFLOW) {
            Serial.println("Data terlalu panjang, diabaikan.");
            return "";
        }

        if (hasil == BARIS_SELESAI) {
            return String(baris);
        }
    }

    return "";
}
#endif