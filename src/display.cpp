
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <cstring>
#include "display.h"

namespace {
const uint8_t SCREEN_WIDTH = 128;
const uint8_t SCREEN_HEIGHT = 64;
const int8_t OLED_RESET = -1;
const uint8_t OLED_ADDRESS = 0x3C;
const int OLED_SDA = 21;
const int OLED_SCL = 22;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool displaySiap = false;
}

// Inisialisasi OLED
void mulaiDisplay() {
    Wire.begin(OLED_SDA, OLED_SCL);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("Peringatan: OLED SSD1306 (0x3C) tidak terdeteksi.");
        displaySiap = false;
        return;
    }

    displaySiap = true;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setTextWrap(false);
    display.display();
}

// Menampilkan header dan pesan pada OLED
void tampilkanPesan(const char* baris1, const char* baris2) {
    if (!displaySiap) {
        return;
    }

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextWrap(false);

    // Header identitas kelompok
    display.setTextSize(1);

    display.setCursor(0, 0);
    display.println("PBLIF3-PC06");

    // Nama perangkat
    display.setCursor(0, 10);
    display.println("SPEKTRUM MARITIM");

    // Garis pemisah
    display.drawFastHLine(
        0, 19, SCREEN_WIDTH, SSD1306_WHITE
    );

    // Pesan baris pertama
    if (baris1 != nullptr && baris1[0] != '\0') {
        display.setCursor(0, 25);
        display.println(baris1);
    }

    // Pesan baris kedua
    if (baris2 != nullptr && baris2[0] != '\0') {
        display.setCursor(0, 42);
        display.println(baris2);
    }

    display.display();
}

// Menampilkan status hasil klasifikasi
void tampilkanStatusOLED(const char* pesan) {
    if (pesan == nullptr) {
        return;
    }

    const char* prefixPeringatan = "PERINGATAN: ";
    const size_t panjangPrefix = 12;

    if (std::strncmp(
        pesan,
        prefixPeringatan,
        panjangPrefix
    ) == 0) {
        tampilkanPesan(
            "PERINGATAN:",
            pesan + panjangPrefix
        );
        return;
    }

    tampilkanPesan(pesan);
}

// Menampilkan kondisi ketika tidak ada data masuk
void tampilkanMenungguSinyal() {
    tampilkanPesan("Menunggu Sinyal...", nullptr);
}
