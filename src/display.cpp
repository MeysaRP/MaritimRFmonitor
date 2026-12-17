
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/Org_01.h>
#include <cstring>
#include "display.h"

namespace {
const uint8_t SCREEN_WIDTH = 128;
const uint8_t SCREEN_HEIGHT = 64;
const int8_t OLED_RESET = -1;
const uint8_t OLED_ADDRESS = 0x3C;
const int OLED_SDA = 21;
const int OLED_SCL = 22;

const char* HEADER_UTAMA = "SPEKTRUM MARITIM";
const char* HEADER_NORMAL = "PEMANTAUAN SPEKTRUM";
const char* FOOTER_NORMAL = "VHF Ch: 16 AIS: OK";
const char* FOOTER_MENUNGGU = "VHF Ch: 16 AIS: -";

const uint8_t UKURAN_IKON_KAPAL_W = 24;
const uint8_t UKURAN_IKON_KAPAL_H = 20;

// Ikon kapal sederhana 24x20 px (cerobong, kabin berjendela, lambung kapal, dan 2 gelombang air)
const uint8_t PROGMEM IKON_KAPAL_BITMAP[] = {
    0x00, 0x00, 0x00,
    0x03, 0x80, 0x00,
    0x03, 0x80, 0x00,
    0x03, 0x80, 0x00,
    0x0F, 0xF0, 0x00,
    0x0D, 0xB0, 0x00,
    0x0D, 0xB0, 0x00,
    0x0F, 0xF0, 0x00,
    0x7F, 0xFF, 0xFE,
    0x3F, 0xFF, 0xFC,
    0x1F, 0xFF, 0xF8,
    0x0F, 0xFF, 0xF0,
    0x07, 0xFF, 0xE0,
    0x00, 0x00, 0x00,
    0x00, 0x00, 0x00,
    0x71, 0xE3, 0xC6,
    0x1E, 0x3C, 0x78,
    0x00, 0x00, 0x00,
    0x71, 0xE3, 0xC6,
    0x1E, 0x3C, 0x78
};

enum LayarAktif {
    LAYAR_BELUM_ADA,
    LAYAR_NORMAL,
    LAYAR_CONSTANT_JAMMING,
    LAYAR_PERIODIC_JAMMING,
    LAYAR_MENUNGGU,
    LAYAR_PESAN_KUSTOM
};

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool displaySiap = false;
LayarAktif layarAktif = LAYAR_BELUM_ADA;
char cacheBaris1[32] = "";
char cacheBaris2[32] = "";

void tampilkanTeksTengah(const char* teks, int16_t y, uint16_t warna = SSD1306_WHITE) {
    if (teks == nullptr || teks[0] == '\0') {
        return;
    }

    int16_t x1 = 0;
    int16_t y1 = 0;
    uint16_t lebar = 0;
    uint16_t tinggi = 0;

    display.getTextBounds(teks, 0, 0, &x1, &y1, &lebar, &tinggi);
    int16_t posisiX = static_cast<int16_t>((SCREEN_WIDTH - static_cast<int16_t>(lebar)) / 2) - x1;
    if (posisiX < 0) {
        posisiX = 0;
    }

    display.setTextColor(warna);
    display.setCursor(posisiX, y);
    display.print(teks);
}

void tampilkanTeksBerkataTengah(
    const char* const kata[],
    size_t jumlahKata,
    int16_t baselineY,
    int16_t jarakSpasi,
    uint16_t warna = SSD1306_WHITE
) {
    uint16_t lebarKata[8] = {0};
    int16_t x1Kata[8] = {0};
    int16_t totalLebar = 0;

    for (size_t i = 0; i < jumlahKata; ++i) {
        int16_t y1 = 0;
        uint16_t tinggi = 0;
        display.getTextBounds(kata[i], 0, 0, &x1Kata[i], &y1, &lebarKata[i], &tinggi);
        totalLebar += static_cast<int16_t>(lebarKata[i]);
        if (i + 1 < jumlahKata) {
            totalLebar += jarakSpasi;
        }
    }

    int16_t posisiX = static_cast<int16_t>((SCREEN_WIDTH - totalLebar) / 2);
    if (posisiX < 0) {
        posisiX = 0;
    }

    display.setTextColor(warna);
    for (size_t i = 0; i < jumlahKata; ++i) {
        display.setCursor(posisiX - x1Kata[i], baselineY);
        display.print(kata[i]);
        posisiX += static_cast<int16_t>(lebarKata[i]) + jarakSpasi;
    }
}

void gambarHeaderNormal(const char* judul = HEADER_UTAMA) {
    display.setFont(nullptr);
    display.setTextSize(1);
    tampilkanTeksTengah(judul, 4, SSD1306_WHITE);
    display.drawFastHLine(0, 14, SCREEN_WIDTH, SSD1306_WHITE);
}

void gambarHeaderPeringatan(const char* judul) {
    display.fillRect(0, 0, SCREEN_WIDTH, 15, SSD1306_WHITE);
    display.setFont(nullptr);
    display.setTextSize(1);
    tampilkanTeksTengah(judul, 4, SSD1306_BLACK);
}

void gambarFooter(const char* teksFooter) {
    display.drawFastHLine(0, 51, SCREEN_WIDTH, SSD1306_WHITE);
    display.setFont(nullptr);
    display.setTextSize(1);
    tampilkanTeksTengah(teksFooter, 54, SSD1306_WHITE);
}

void gambarFooterJamming() {
    display.drawFastHLine(0, 51, SCREEN_WIDTH, SSD1306_WHITE);
    display.setFont(&Org_01);
    display.setTextSize(1);

    const char* const kataFooter[] = {"VHF", "Ch:", "16", "AIS:", "Terganggu"};
    tampilkanTeksBerkataTengah(kataFooter, 5, 59, 5, SSD1306_WHITE);
}

void siapkanCanvas() {
    display.clearDisplay();
    display.setTextWrap(false);
    display.setFont(nullptr);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
}
}

void mulaiDisplay() {
    Wire.begin(OLED_SDA, OLED_SCL);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("Peringatan: OLED SSD1306 (0x3C) tidak terdeteksi.");
        displaySiap = false;
        return;
    }

    displaySiap = true;
    layarAktif = LAYAR_BELUM_ADA;
    cacheBaris1[0] = '\0';
    cacheBaris2[0] = '\0';

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setTextWrap(false);
    display.setTextWrap(false);
    display.display();
}

void tampilkanNormalOLED() {
    if (!displaySiap || layarAktif == LAYAR_NORMAL) {
        return;
    }

    siapkanCanvas();
    gambarHeaderPeringatan(HEADER_NORMAL);

    // Sejajarkan ikon kapal (24px) + jarak (10px) + teks NORMAL/Status: Aman (72px) = 106px agar simetris
    const int16_t jarakIkonTeks = 10;
    const int16_t lebarBlokTeks = 72;
    const int16_t totalLebarKonten = UKURAN_IKON_KAPAL_W + jarakIkonTeks + lebarBlokTeks;
    const int16_t awalX = (SCREEN_WIDTH - totalLebarKonten) / 2;
    const int16_t teksX = awalX + UKURAN_IKON_KAPAL_W + jarakIkonTeks;

    display.drawBitmap(awalX, 23, IKON_KAPAL_BITMAP, UKURAN_IKON_KAPAL_W, UKURAN_IKON_KAPAL_H, SSD1306_WHITE);

    display.setFont(nullptr);
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(teksX, 20);
    display.print("NORMAL");

    display.setTextSize(1);
    display.setCursor(teksX, 40);
    display.print("Status: Aman");

    gambarFooter(FOOTER_NORMAL);
    display.display();
    layarAktif = LAYAR_NORMAL;
}

void tampilkanConstantJammingOLED() {
    if (!displaySiap || layarAktif == LAYAR_CONSTANT_JAMMING) {
        return;
    }

    siapkanCanvas();
    gambarHeaderPeringatan("PERINGATAN BAHAYA");

    display.setFont(nullptr);
    display.setTextSize(1);
    tampilkanTeksTengah("CONSTANT JAMMING", 22, SSD1306_WHITE);
    tampilkanTeksTengah("Status: Gangguan", 37, SSD1306_WHITE);

    gambarFooterJamming();
    display.display();
    layarAktif = LAYAR_CONSTANT_JAMMING;
}

void tampilkanPeriodicJammingOLED() {
    if (!displaySiap || layarAktif == LAYAR_PERIODIC_JAMMING) {
        return;
    }

    siapkanCanvas();
    gambarHeaderPeringatan("PERINGATAN WASPADA");

    display.setFont(nullptr);
    display.setTextSize(1);
    tampilkanTeksTengah("PERIODIC JAMMING", 22, SSD1306_WHITE);

    display.setFont(&Org_01);
    display.setTextSize(1);
    tampilkanTeksTengah("Status: Gangguan Berkala", 42, SSD1306_WHITE);

    gambarFooterJamming();
    display.display();
    layarAktif = LAYAR_PERIODIC_JAMMING;
}

void tampilkanMenungguSinyal() {
    if (!displaySiap || layarAktif == LAYAR_MENUNGGU) {
        return;
    }

    siapkanCanvas();
    gambarHeaderNormal();

    display.setFont(nullptr);
    display.setTextSize(1);
    tampilkanTeksTengah("MENUNGGU SINYAL...", 22, SSD1306_WHITE);
    tampilkanTeksTengah("Belum ada data", 37, SSD1306_WHITE);

    gambarFooter(FOOTER_MENUNGGU);
    display.display();
    layarAktif = LAYAR_MENUNGGU;
}

void tampilkanPesan(const char* baris1, const char* baris2) {
    if (!displaySiap) {
        return;
    }

    const char* teks1 = (baris1 != nullptr) ? baris1 : "";
    const char* teks2 = (baris2 != nullptr) ? baris2 : "";

    if (
        layarAktif == LAYAR_PESAN_KUSTOM &&
        std::strncmp(cacheBaris1, teks1, sizeof(cacheBaris1)) == 0 &&
        std::strncmp(cacheBaris2, teks2, sizeof(cacheBaris2)) == 0
    ) {
        return;
    }

    std::strncpy(cacheBaris1, teks1, sizeof(cacheBaris1) - 1);
    cacheBaris1[sizeof(cacheBaris1) - 1] = '\0';
    std::strncpy(cacheBaris2, teks2, sizeof(cacheBaris2) - 1);
    cacheBaris2[sizeof(cacheBaris2) - 1] = '\0';

    siapkanCanvas();
    gambarHeaderNormal();

    display.setFont(nullptr);
    display.setTextSize(1);
    if (teks1[0] != '\0') {
        tampilkanTeksTengah(teks1, 22, SSD1306_WHITE);
    }
    if (teks2[0] != '\0') {
        tampilkanTeksTengah(teks2, 37, SSD1306_WHITE);
    }

    gambarFooter(FOOTER_MENUNGGU);
    display.display();
    layarAktif = LAYAR_PESAN_KUSTOM;
}

// Menampilkan status hasil klasifikasi
void tampilkanStatusOLED(const char* pesan) {
    if (pesan == nullptr) {
        return;
    }

    if (std::strcmp(pesan, "Status: Aman") == 0) {
        tampilkanNormalOLED();
        return;
    }

    if (std::strcmp(pesan, "PERINGATAN: Constant Jamming") == 0) {
        tampilkanConstantJammingOLED();
        return;
    }

    if (std::strcmp(pesan, "PERINGATAN: Periodic Jamming") == 0) {
        tampilkanPeriodicJammingOLED();
        return;
    }

    const char* prefixPeringatan = "PERINGATAN: ";
    const size_t panjangPrefix = std::strlen(prefixPeringatan);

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
