# MaritimRFmonitor

**Rancang Bangun Perangkat Portable Visualisasi Status Deteksi Jamming Spektrum Maritim Berbasis ESP32**

Repository: <https://github.com/MeysaRP/MaritimRFmonitor>

---

## 1. Identitas Kelompok

- **Kode Proyek PBL:** PBLIF3-PC06
- **Anggota Kelompok:**
  - **Meysa Ramelia Putri** — Penerimaan & validasi data USB Serial (`input.h`, `input.cpp`), pengujian komunikasi Serial USB, serta penyusunan dokumentasi (`README.md`).
  - **Jelita Aulia** — Visualisasi OLED & indikator LED (`display.h`, `display.cpp`, `led.h`, `led.cpp`), logika watchdog, serta integrasi program utama (`main.ino`).

---

## 2. Latar Belakang dan Tujuan Proyek

Gangguan spektrum frekuensi radio (*RF jamming*) pada komunikasi maritim dapat mengganggu pengiriman informasi navigasi dan keselamatan pelayaran. Dalam sistem pemantauan berbasis komputer/laptop, hasil klasifikasi kondisi spektrum perlu ditampilkan pada perangkat indikator lokal yang ringkas, mudah dibaca, dan responsif terhadap kondisi darurat maupun terputusnya koneksi data.

**Tujuan proyek ini** adalah merancang dan mengimplementasikan perangkat visualisasi portabel berbasis mikrokontroler **ESP32 DOIT DevKit V1** yang menerima label hasil klasifikasi status jamming dari laptop/PC melalui **USB Serial**, lalu menampilkannya secara lokal melalui layar **OLED SSD1306 I2C** dan **tiga indikator LED** (Hijau, Merah, dan Kuning), lengkap dengan mekanisme **watchdog 5 detik** untuk mendeteksi hilangnya aliran data.

---

## 3. Deskripsi serta Batasan Fungsi Sistem

- Perangkat ESP32 berfungsi **khusus sebagai unit penerima dan visualisasi status lokal** dari hasil klasifikasi yang dikirim oleh perangkat eksternal (laptop/PC).
- **ESP32 tidak melakukan akuisisi sinyal RF maupun klasifikasi/deteksi jamming AI secara langsung.**
- Komunikasi antara laptop/PC dan ESP32 menggunakan **USB Serial** pada baud rate **115200 bps** (**bukan Wi-Fi**).
- Program hanya menerima dan memproses tiga label status resmi secara *case-sensitive*:
  - `Normal`
  - `Constant Jamming`
  - `Periodic Jamming`
- Input kosong maupun label yang tidak dikenali diabaikan dan **tidak** me-reset timer watchdog.

---

## 4. Arsitektur Sistem

Alur kerja sistem dari pengirim hingga indikator lokal:

```text
+-------------------+       USB Serial (115200 bps)       +------------------------+
|                   |  Label: Normal / Constant Jamming   |                        |
|     Laptop/PC     | -------- / Periodic Jamming ------> |  ESP32 DOIT DevKit V1  |
| (Pengirim Status) |             (akhiran \n)            |    (Penerima & Logic)  |
+-------------------+                                     +-----------+------------+
                                                                      |
                                        +-----------------------------+-----------------------------+
                                        |                                                           |
                                        v                                                           v
                        +-------------------------------+                           +-------------------------------+
                        |  OLED 0.96" SSD1306 (I2C 0x3C)|                           |         3 Indikator LED       |
                        |  SDA: GPIO 21 | SCL: GPIO 22  |                           | Hijau: 25 | Merah: 26 | Kng:27|
                        +-------------------------------+                           +-------------------------------+
```

---

## 5. Daftar Komponen Perangkat Keras

Komponen yang digunakan sesuai konfigurasi kode dan spesifikasi perangkat:

1. **Mikrokontroler:** ESP32 DOIT DevKit V1 (ESP-WROOM-32)
2. **Layar Display:** OLED 0.96 inci SSD1306 I2C (resolusi `128x64`, alamat I2C `0x3C`)
3. **Indikator Visual LED:**
   - 1x LED Hijau (status `Normal`)
   - 1x LED Merah (status `Constant Jamming`)
   - 1x LED Kuning/Oranye (status `Periodic Jamming`)
4. **Resistor pembatas arus LED** (sesuai rangkaian LED pada breadboard/PCB)
5. **Kabel USB Data** (koneksi USB Serial Laptop/PC ke ESP32)
6. **Laptop/PC** (pengirim label klasifikasi & sumber daya USB)

---

## 6. Konfigurasi Pin

Pemetaan pin GPIO ESP32 berdasarkan [main.ino](src/main.ino) dan [display.cpp](src/display.cpp):

| Komponen / Fungsi | Pin GPIO ESP32 | Keterangan |
|---|---|---|
| LED Hijau | `GPIO 25` | Menyala saat status `Normal` |
| LED Merah | `GPIO 26` | Menyala saat status `Constant Jamming` |
| LED Kuning / Oranye | `GPIO 27` | Menyala saat status `Periodic Jamming` |
| OLED I2C `SDA` | `GPIO 21` | Jalur data I2C menuju SSD1306 (`0x3C`) |
| OLED I2C `SCL` | `GPIO 22` | Jalur clock I2C menuju SSD1306 (`0x3C`) |
| Komunikasi Data & Power | Port USB (UART0) | USB Serial `115200 bps` |

---

## 7. Protokol Komunikasi Serial USB

- **Antarmuka:** USB Serial (UART)
- **Baud Rate:** `115200` bps (`8N1`)
- **Format Pesan:** Satu label klasifikasi per baris, diakhiri karakter newline (`\n` atau `\r\n`).
- **Mekanisme Pembacaan ([input.cpp](src/input.cpp)):**
  - Pembacaan bersifat **non-blocking** karakter demi karakter agar tidak menghambat `loop()` maupun kerja watchdog.
  - Karakter `\r` dan byte null (`\0`) diabaikan; spasi berlebih di awal/akhir baris dipangkas otomatis.
  - Data belum dianggap lengkap sebelum karakter `\n` diterima.
  - Kapasitas buffer baris adalah `64` byte (maksimum `63` karakter per pesan). Jika melebihi kapasitas, sisa karakter dibuang hingga `\n`, serial mencetak `"Data terlalu panjang, diabaikan."`, dan data tersebut tidak diproses.
  - Baris kosong (`""` setelah trim) diabaikan.
  - Label di luar tiga label resmi memicu pesan Serial `"Data tidak dikenal, diabaikan."` tanpa mengubah status LED/OLED dan tanpa me-reset watchdog.

---

## 8. Penjelasan Tiga Label Klasifikasi

1. **`Normal`**: Spektrum radio maritim berada dalam kondisi normal tanpa gangguan jamming.
2. **`Constant Jamming`**: Terdeteksi sinyal gangguan jamming yang bersifat terus-menerus (*continuous/constant*).
3. **`Periodic Jamming`**: Terdeteksi sinyal gangguan jamming yang muncul secara berkala/periodik.

---

## 9. Struktur Folder Repository

```text
MaritimRFmonitor/
├── .gitignore
├── .vscode/
│   ├── c_cpp_properties.json
│   ├── extensions.json
│   └── launch.json
├── platformio.ini
├── README.md
├── src/
│   ├── display.cpp
│   ├── display.h
│   ├── input.cpp
│   ├── input.h
│   ├── led.cpp
│   ├── led.h
│   ├── main.ino
│   ├── output.cpp
│   └── output.h
└── tests/
    ├── test_input.cpp
    ├── test_led.cpp
    ├── test_output.cpp
    ├── test_serial_usb.py
    └── test_watchdog.cpp
```

---

## 10. Penjelasan Fungsi Setiap File Program

| File | Fungsi Utama |
|---|---|
| [src/main.ino](src/main.ino) | Program utama (`setup()` dan `loop()`): menginisialisasi Serial `115200`, pin GPIO LED, OLED, memproses status dari `bacaStatus()`, mengendalikan LED & OLED, serta menjalankan watchdog 5 detik. |
| [src/input.h](src/input.h) & [src/input.cpp](src/input.cpp) | Penerimaan data USB Serial non-blocking berbasis buffer karakter hingga `\n` (`bacaStatus()`, `prosesKarakterSerial()`, `resetBufferSerial()`) serta validasi dan konversi label (`adalahLabelValid()`, `parseLabelStatus()`). |
| [src/output.h](src/output.h) & [src/output.cpp](src/output.cpp) | Mendefinisikan `enum StatusJamming` (`NORMAL`, `CONSTANT_JAMMING`, `PERIODIC_JAMMING`, `STATUS_TIDAK_DIKENAL`) dan memetakan status ke string tampilan melalui `pesanStatus()`. |
| [src/led.h](src/led.h) & [src/led.cpp](src/led.cpp) | Mendefinisikan struktur `StatusLED` (`hijau`, `merah`, `kuning`) dan pemetaan logika nyala LED melalui `indikatorLED()`. |
| [src/display.h](src/display.h) & [src/display.cpp](src/display.cpp) | Driver OLED SSD1306 I2C `128x64` alamat `0x3C` (`mulaiDisplay()`, `tampilkanPesan()`, `tampilkanStatusOLED()`, `tampilkanMenungguSinyal()`). |
| [tests/test_input.cpp](tests/test_input.cpp) | Pengujian logika buffering Serial, `\r\n`, data kosong, data parsial, overflow, serta validasi tiga label pada `input.cpp`. |
| [tests/test_led.cpp](tests/test_led.cpp) | Pengujian pemetaan `indikatorLED()` untuk status Normal, Constant Jamming, Periodic Jamming, dan Unknown dengan `assert`. |
| [tests/test_output.cpp](tests/test_output.cpp) | Pengujian string keluaran `pesanStatus()` dengan `assert`. |
| [tests/test_watchdog.cpp](tests/test_watchdog.cpp) | Simulasi logika timeout watchdog 5 detik (kondisi awal, penerimaan sinyal, sebelum 5 detik, tepat/setelah 5 detik, dan pemulihan sinyal). |
| [tests/test_serial_usb.py](tests/test_serial_usb.py) | Skrip Python untuk mengirim skenario uji label melalui port USB Serial langsung ke ESP32. |
| [platformio.ini](platformio.ini) | Konfigurasi environment build PlatformIO (`esp32doit-devkit-v1`, framework `arduino`, `monitor_speed = 115200`, `lib_deps`). |

---

## 11. Instalasi Software dan Library

### Software yang Dibutuhkan
1. **Visual Studio Code (VS Code)**
2. **Ekstensi PlatformIO IDE** (`platformio.platformio-ide`)
3. **Driver USB-to-UART ESP32** (CP210x atau CH340, sesuai chip USB pada board ESP32 DOIT DevKit V1)
4. **Python 3 + `pyserial`** *(opsional, untuk menjalankan skrip `tests/test_serial_usb.py`; Python bawaan PlatformIO di `.platformio/penv` sudah menyertakan `pyserial`)*

### Library Arduino / PlatformIO
Dideklarasikan otomatis di [platformio.ini](platformio.ini):
- `adafruit/Adafruit GFX Library @ ^1.11.9`
- `adafruit/Adafruit SSD1306 @ ^2.5.9`
- `Adafruit BusIO` *(terpasang otomatis sebagai dependensi Adafruit GFX/SSD1306)*
- `Wire` *(bawaan framework Arduino ESP32)*

---

## 12. Cara Konfigurasi, Compile, dan Upload Firmware (PlatformIO)

1. Pastikan konfigurasi [platformio.ini](platformio.ini) sudah sesuai:
   ```ini
   [env:esp32doit-devkit-v1]
   platform = espressif32
   board = esp32doit-devkit-v1
   framework = arduino
   monitor_speed = 115200
   monitor_eol = LF
   monitor_echo = yes
   upload_speed = 921600

   lib_deps =
       adafruit/Adafruit GFX Library @ ^1.11.9
       adafruit/Adafruit SSD1306 @ ^2.5.9
   ```
2. **Compile (Build) firmware:**
   ```powershell
   pio run
   ```
   *(Jika `pio` belum terdaftar di `PATH` Windows, gunakan path lengkap: `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run`)*
3. **Upload firmware ke ESP32:**
   Hubungkan ESP32 DOIT DevKit V1 ke laptop melalui kabel USB, lalu jalankan:
   ```powershell
   pio run --target upload
   ```
   *(Jika diperlukan, tambahkan `--upload-port COMx` sesuai port COM ESP32 pada Device Manager.)*
4. **Buka Serial Monitor:**
   ```powershell
   pio device monitor
   ```

---

## 13. Pemetaan Status ke OLED dan LED

Berdasarkan implementasi pada [output.cpp](src/output.cpp), [display.cpp](src/display.cpp), [led.cpp](src/led.cpp), dan [main.ino](src/main.ino):

| Kondisi / Input Serial | Tampilan OLED (128x64) | LED Hijau (GPIO 25) | LED Merah (GPIO 26) | LED Kuning (GPIO 27) | Output Serial Monitor |
|---|---|---|---|---|---|
| Awal menyala / Timeout >= 5 detik | Baris 1: `Menunggu Sinyal...` | `OFF` | `OFF` | `OFF` | `Menunggu Sinyal...` |
| `Normal` | Baris 1: `Status: Aman` | **`ON`** | `OFF` | `OFF` | `Status: Aman` + status LED |
| `Constant Jamming` | Baris 1: `PERINGATAN:`<br>Baris 2: `Constant Jamming` | `OFF` | **`ON`** | `OFF` | `PERINGATAN: Constant Jamming` + status LED |
| `Periodic Jamming` | Baris 1: `PERINGATAN:`<br>Baris 2: `Periodic Jamming` | `OFF` | `OFF` | **`ON`** | `PERINGATAN: Periodic Jamming` + status LED |
| Baris kosong (`""` / spasi saja) | Tidak berubah | Tidak berubah | Tidak berubah | Tidak berubah | *(diabaikan tanpa pesan)* |
| Label tidak dikenal | Tidak berubah | Tidak berubah | Tidak berubah | Tidak berubah | `Data tidak dikenal, diabaikan.` |

> Catatan tampilan OLED: pada [display.cpp](src/display.cpp), bagian atas layar menampilkan header `MaritimRFmonitor` dengan garis pemisah horizontal, sedangkan pesan status untuk `PERINGATAN: Constant Jamming` dan `PERINGATAN: Periodic Jamming` dipecah pada kata `PERINGATAN:` menjadi 2 baris agar tidak terpotong di tengah kata pada lebar layar 128 piksel.

---

## 14. Mekanisme Watchdog

Logika watchdog pada [main.ino](src/main.ino) bekerja sebagai berikut:
- Konstanta timeout ditetapkan sebesar `BATAS_WAKTU_SINYAL = 5000` (5 detik).
- Saat pertama kali menyala (`setup()`), `sinyalDiterima = false`, seluruh LED dimatikan, dan OLED menampilkan `Menunggu Sinyal...`.
- Setiap kali **salah satu dari tiga label valid** (`Normal`, `Constant Jamming`, atau `Periodic Jamming`) diterima:
  - `waktuSinyalTerakhir = millis()` diperbarui.
  - `sinyalDiterima = true` dan `statusMenungguDitampilkan = false`.
- Data kosong maupun label tidak dikenal **tidak** memperbarui `waktuSinyalTerakhir`.
- Jika `millis() - waktuSinyalTerakhir >= 5000` tanpa menerima label valid baru:
  - Watchdog aktif (`statusMenungguDitampilkan` berubah menjadi `true` agar pembaruan hanya dieksekusi satu kali saat transisi).
  - Ketiga LED dimatikan (`matikanSemuaLED()`).
  - Serial mencetak `Menunggu Sinyal...` dan OLED menampilkan `Menunggu Sinyal...`.
- Ketika label valid baru kembali dikirim melalui USB Serial setelah watchdog aktif, perangkat langsung keluar dari kondisi menunggu dan memperbarui OLED serta LED sesuai label baru.

---

## 15. Cara Menjalankan Pengujian Serial USB

### A. Pengujian Manual via Serial Monitor (PlatformIO / Terminal Serial)
1. Upload firmware ke ESP32 dan buka Serial Monitor pada baud rate `115200` dengan akhiran baris **LF (`\n`)** atau **CRLF (`\r\n`)**.
2. Pastikan pesan pembuka tampil dan ketiga LED mati:
   ```text
   === PBLIF3-PC06 - Jamming Visualizer ===
   MaritimRFmonitor | Visualisasi Status Jamming
   Menunggu data klasifikasi...
   Kirim: Normal, Constant Jamming, atau Periodic Jamming
   ```
3. Kirim secara bertahap dan amati Serial Monitor, OLED, serta LED:
   - Kirim `Normal` → LED Hijau menyala, OLED tampil `Status: Aman`.
   - Kirim `Constant Jamming` → LED Merah menyala, OLED tampil `PERINGATAN:` / `Constant Jamming`.
   - Kirim `Periodic Jamming` → LED Kuning menyala, OLED tampil `PERINGATAN:` / `Periodic Jamming`.
   - Kirim baris kosong (tekan Enter / spasi lalu Enter) → diabaikan, status aktif tidak berubah dan timer watchdog tidak ter-reset.
   - Kirim `Tes Salah` atau `normal` → Serial mencetak `Data tidak dikenal, diabaikan.`, status aktif tidak berubah, watchdog tidak ter-reset.
   - Kirim beberapa label valid berulang-ulang dengan jeda `< 5 detik` → status berganti responsif tanpa memicu timeout.
   - Hentikan pengiriman selama `>= 5 detik` → semua LED mati, Serial dan OLED menampilkan `Menunggu Sinyal...`.
   - Kirim kembali `Normal` setelah watchdog aktif → LED Hijau menyala kembali dan OLED menampilkan `Status: Aman`.

### B. Pengujian Terotomasi ke Port Serial ESP32 (`tests/test_serial_usb.py`)
Setelah board ESP32 terhubung (misalnya pada `COM3`):
```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" tests/test_serial_usb.py --port COM3 --uji-watchdog
```

### C. Kompilasi Unit Test Logika (Desktop C++)
Jika compiler `g++` tersedia di komputer Anda:
```powershell
g++ -std=c++17 tests/test_input.cpp src/input.cpp src/output.cpp -o test_input.exe; .\test_input.exe
g++ -std=c++17 tests/test_output.cpp src/output.cpp -o test_output.exe; .\test_output.exe
g++ -std=c++17 tests/test_led.cpp src/led.cpp -o test_led.exe; .\test_led.exe
g++ -std=c++17 tests/test_watchdog.cpp -o test_watchdog.exe; .\test_watchdog.exe
```

---

## 16. Tabel Pengujian dan Hasil Pengujian

> Status di bawah memisahkan secara jujur pengujian perangkat lunak/kompilasi yang **sudah dijalankan** dengan pengujian hardware fisik yang **baru disiapkan dan belum dilakukan langsung pada perangkat fisik**.

### A. Pengujian Build & Kompilasi Firmware
| No | Jenis Pengujian | Lingkungan | Hasil Teramati |
|---|---|---|---|
| 1 | Build firmware PlatformIO (`pio run` untuk `esp32doit-devkit-v1`) | PlatformIO Core 6.2.0 (`espressif32`) | **LULUS (`SUCCESS`)** — RAM `6.7%`, Flash `23.0%`, menghasilkan `firmware.bin` tanpa error. |

### B. Unit Test Logika (`tests/*.cpp`)
| No | Berkas Uji | Cakupan Pengujian | Status Saat Ini |
|---|---|---|---|
| 1 | [tests/test_input.cpp](tests/test_input.cpp) | Penerimaan `Normal`, `Constant Jamming`, `Periodic Jamming`, `\r\n`, data kosong, label tidak dikenal, data parsial tanpa `\n`, pengiriman berulang, dan overflow buffer | **Disiapkan** *(belum dijalankan di mesin ini karena compiler `g++`/`clang++` belum terpasang di `PATH`)* |
| 2 | [tests/test_output.cpp](tests/test_output.cpp) | Pemetaan enum `StatusJamming` ke string pesan | **Disiapkan** *(belum dijalankan di mesin ini karena `g++` tidak tersedia di `PATH`)* |
| 3 | [tests/test_led.cpp](tests/test_led.cpp) | Pemetaan `indikatorLED()` untuk 4 kondisi | **Disiapkan** *(belum dijalankan di mesin ini karena `g++` tidak tersedia di `PATH`)* |
| 4 | [tests/test_watchdog.cpp](tests/test_watchdog.cpp) | Simulasi logika watchdog 5 detik dan pemulihan sinyal | **Disiapkan** *(belum dijalankan di mesin ini; logika simulasi di file test terpisah dari `main.ino`)* |

### C. Pengujian Fungsional Perangkat Keras & Serial USB
| No | Skenario Pengujian | Ekspektasi Sistem | Status Saat Ini |
|---|---|---|---|
| 1 | Pengiriman label `Normal` via USB Serial (`115200`) | OLED: `Status: Aman`; LED Hijau (GPIO 25) ON; Merah & Kuning OFF | **Belum Diuji Secara Fisik** *(membutuhkan hardware ESP32 + OLED + LED)* |
| 2 | Pengiriman label `Constant Jamming` via USB Serial | OLED: `PERINGATAN:` / `Constant Jamming`; LED Merah (GPIO 26) ON; Hijau & Kuning OFF | **Belum Diuji Secara Fisik** *(membutuhkan hardware)* |
| 3 | Pengiriman label `Periodic Jamming` via USB Serial | OLED: `PERINGATAN:` / `Periodic Jamming`; LED Kuning (GPIO 27) ON; Hijau & Merah OFF | **Belum Diuji Secara Fisik** *(membutuhkan hardware)* |
| 4 | Pengiriman data kosong (`\n` atau spasi) | Diabaikan, status aktif tidak berubah, watchdog tidak ter-reset | **Belum Diuji Secara Fisik** *(membutuhkan hardware)* |
| 5 | Pengiriman label tidak dikenal | Serial cetak `Data tidak dikenal, diabaikan.`; watchdog tidak ter-reset | **Belum Diuji Secara Fisik** *(membutuhkan hardware)* |
| 6 | Pengiriman data berulang + jeda timeout >= 5 detik + pemulihan | Status berganti tiap kiriman valid; setelah 5 detik tanpa data valid semua LED mati dan OLED tampil `Menunggu Sinyal...`; kembali aktif saat label valid dikirim lagi | **Belum Diuji Secara Fisik** *(membutuhkan hardware)* |

---

## 17. Keterbatasan Sistem dan Pengembangan Selanjutnya

### Keterbatasan Saat Ini
1. **Validasi label bersifat *case-sensitive* dan exact match:** Pengirim pada laptop/PC harus mengirim persis `Normal`, `Constant Jamming`, atau `Periodic Jamming` dengan akhiran `\n`.
2. **Panjang maksimum satu pesan Serial adalah 63 karakter** sesuai ukuran buffer `UKURAN_BUFFER_SERIAL = 64` di [input.cpp](src/input.cpp).
3. **Komunikasi bersifat satu arah untuk data klasifikasi (PC → ESP32):** ESP32 mencetak log diagnostik ke Serial Monitor, namun belum ada protokol *acknowledgement* (ACK/NACK) terstruktur yang diproses oleh aplikasi pengirim.
4. **Unit test watchdog ([tests/test_watchdog.cpp](tests/test_watchdog.cpp)) masih berupa simulasi lokal**, belum terhubung langsung ke fungsi produksi karena logika watchdog masih berada di dalam `loop()` pada [main.ino](src/main.ino).

### Pengembangan Selanjutnya
1. Melakukan pengujian menyeluruh langsung pada perangkat keras ESP32 DOIT DevKit V1, OLED SSD1306, dan tiga LED menggunakan [tests/test_serial_usb.py](tests/test_serial_usb.py) maupun aplikasi pengirim klasifikasi sebenarnya.
2. Mengekstrak logika watchdog di [main.ino](src/main.ino) ke modul terpisah agar `tests/test_watchdog.cpp` dapat menguji kode produksi secara langsung.
3. Menambahkan indikator waktu/timestamp atau pencatatan log kejadian jamming apabila dibutuhkan pada tahap pengembangan berikutnya.
