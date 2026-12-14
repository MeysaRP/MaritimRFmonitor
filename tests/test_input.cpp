#include <iostream>
#include <cassert>
#include <cstring>
#include "../src/input.h"

using namespace std;

const string RESET  = "\033[0m";
const string GREEN  = "\033[32m";
const string RED    = "\033[31m";
const string YELLOW = "\033[33m";
const string CYAN   = "\033[36m";
const string BOLD   = "\033[1m";

void garis() {
    cout << CYAN
         << "+--------------------------------------------------+\n"
         << RESET;
}

void tampilkanHasil(const string& pesan) {
    cout << "  " << GREEN << "[PASS] " << RESET
         << pesan << "\n";
}

HasilBufferSerial kirimString(
    BufferSerialInput& buffer,
    const char* teks,
    char* hasilBaris,
    size_t kapasitas
) {
    HasilBufferSerial hasil = BARIS_BELUM_SELESAI;
    for (size_t i = 0; teks[i] != '\0'; i++) {
        hasil = prosesKarakterSerial(buffer, teks[i], hasilBaris, kapasitas);
    }
    return hasil;
}

int main() {
    BufferSerialInput buffer;
    char baris[UKURAN_BUFFER_SERIAL];

    cout << CYAN << BOLD;
    garis();
    cout << "          MARITIME RF MONITOR\n";
    cout << "         SERIAL INPUT & LABEL TEST\n";
    garis();
    cout << RESET;

    // 1. Label Normal (termasuk spasi ujung dan akhiran \r\n)
    cout << "\n" << GREEN << BOLD
         << "  [TEST 01] LABEL NORMAL\n" << RESET;
    resetBufferSerial(buffer);
    assert(kirimString(buffer, "  Normal \r\n", baris, sizeof(baris)) == BARIS_SELESAI);
    assert(strcmp(baris, "Normal") == 0);
    assert(adalahLabelValid(baris));
    assert(parseLabelStatus(baris) == NORMAL);
    tampilkanHasil("Label 'Normal' terbaca dan tervalidasi");

    // 2. Label Constant Jamming
    cout << "\n" << RED << BOLD
         << "  [TEST 02] LABEL CONSTANT JAMMING\n" << RESET;
    assert(kirimString(buffer, "Constant Jamming\n", baris, sizeof(baris)) == BARIS_SELESAI);
    assert(strcmp(baris, "Constant Jamming") == 0);
    assert(adalahLabelValid(baris));
    assert(parseLabelStatus(baris) == CONSTANT_JAMMING);
    tampilkanHasil("Label 'Constant Jamming' terbaca dan tervalidasi");

    // 3. Label Periodic Jamming
    cout << "\n" << YELLOW << BOLD
         << "  [TEST 03] LABEL PERIODIC JAMMING\n" << RESET;
    assert(kirimString(buffer, "Periodic Jamming\n", baris, sizeof(baris)) == BARIS_SELESAI);
    assert(strcmp(baris, "Periodic Jamming") == 0);
    assert(adalahLabelValid(baris));
    assert(parseLabelStatus(baris) == PERIODIC_JAMMING);
    tampilkanHasil("Label 'Periodic Jamming' terbaca dan tervalidasi");

    // 4. Data kosong
    cout << "\n" << CYAN << BOLD
         << "  [TEST 04] DATA KOSONG\n" << RESET;
    assert(kirimString(buffer, "   \r\n", baris, sizeof(baris)) == BARIS_SELESAI);
    assert(strcmp(baris, "") == 0);
    assert(!adalahLabelValid(baris));
    assert(parseLabelStatus(baris) == STATUS_TIDAK_DIKENAL);
    tampilkanHasil("Data kosong terdeteksi dan ditolak validasinya");

    // 5. Label tidak dikenal & sensitivitas huruf
    cout << "\n" << RED << BOLD
         << "  [TEST 05] LABEL TIDAK DIKENAL\n" << RESET;
    assert(kirimString(buffer, "Jamming Acak\n", baris, sizeof(baris)) == BARIS_SELESAI);
    assert(!adalahLabelValid(baris));
    assert(parseLabelStatus(baris) == STATUS_TIDAK_DIKENAL);
    assert(!adalahLabelValid("normal"));
    assert(!adalahLabelValid(nullptr));
    tampilkanHasil("Label tidak dikenal ditolak dengan aman");

    // 6. Data tidak lengkap (tanpa newline)
    cout << "\n" << YELLOW << BOLD
         << "  [TEST 06] DATA TIDAK LENGKAP\n" << RESET;
    resetBufferSerial(buffer);
    assert(kirimString(buffer, "Constant", baris, sizeof(baris)) == BARIS_BELUM_SELESAI);
    assert(strcmp(baris, "") == 0);
    assert(kirimString(buffer, " Jamming\n", baris, sizeof(baris)) == BARIS_SELESAI);
    assert(strcmp(baris, "Constant Jamming") == 0);
    tampilkanHasil("Data parsial ditahan sampai newline diterima");

    // 7. Pengiriman berulang & proteksi buffer overflow
    cout << "\n" << CYAN << BOLD
         << "  [TEST 07] PENGIRIMAN BERULANG & OVERFLOW\n" << RESET;
    assert(kirimString(buffer, "Normal\n", baris, sizeof(baris)) == BARIS_SELESAI);
    assert(parseLabelStatus(baris) == NORMAL);
    assert(kirimString(buffer, "Periodic Jamming\n", baris, sizeof(baris)) == BARIS_SELESAI);
    assert(parseLabelStatus(baris) == PERIODIC_JAMMING);

    const char* pesanPanjang =
        "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\n";
    assert(kirimString(buffer, pesanPanjang, baris, sizeof(baris)) == BARIS_OVERFLOW);
    assert(kirimString(buffer, "Normal\n", baris, sizeof(baris)) == BARIS_SELESAI);
    assert(parseLabelStatus(baris) == NORMAL);
    tampilkanHasil("Pengiriman berulang dan pemulihan overflow berhasil");

    cout << "\n";
    garis();
    cout << GREEN << BOLD
         << "       SEMUA PENGUJIAN INPUT BERHASIL!\n"
         << RESET;
    garis();

    return 0;
}
