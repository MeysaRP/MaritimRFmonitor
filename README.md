# MaritimRFmonitor

**Rancang Bangun Perangkat Portable Visualisasi Status Deteksi Jamming Spektrum Maritim Berbasis ESP32**

Repository: <https://github.com/MeysaRP/MaritimRFmonitor>

---

## 1. Identitas Kelompok

- **Kode Proyek PBL:** PBLIF3-PC06
- **Judul Proyek:** Rancang Bangun Perangkat Portable Visualisasi Status Deteksi Jamming Spektrum Maritim Berbasis ESP32
- **Anggota Kelompok:**
  - **Meysa Ramelia Putri (3312501018)** — Penerimaan dan validasi data USB Serial (`src/input.h`, `src/input.cpp`), pengujian komunikasi Serial USB (`tests/test_input.cpp`, `tests/test_serial_usb.py`), serta penyusunan dokumentasi `README.md` (Bagian 1–12).
  - **Jelita Aulia** — Visualisasi OLED dan indikator LED (`src/display.h`, `src/display.cpp`, `src/led.h`, `src/led.cpp`), logika watchdog, serta integrasi program utama (`src/main.ino`).

---

## 2. Latar Belakang dan Tujuan Proyek

Gangguan spektrum frekuensi radio (*RF jamming*) pada komunikasi maritim dapat menghambat penerimaan informasi navigasi dan keselamatan pelayaran. Pada sistem pemantauan spektrum berbasis komputer atau laptop, hasil klasifikasi kondisi spektrum perlu ditampilkan melalui perangkat indikator lokal yang portabel, ringkas, mudah dibaca, serta mampu memberikan peringatan cepat ketika terjadi gangguan ataupun saat aliran data terputus.

**Tujuan proyek ini** adalah merancang dan membangun perangkat visualisasi status deteksi jamming berbasis mikrokontroler **ESP32 DOIT DevKit V1** yang menerima label klasifikasi dari laptop/PC melalui **USB Serial**, kemudian menampilkannya secara lokal pada layar **OLED SSD1306 I2C** dan **tiga indikator LED** (Hijau, Merah, dan Kuning), dilengkapi mekanisme **watchdog 5 detik** untuk mendeteksi ketiadaan data masuk.

---

## 3. Deskripsi serta Batasan Fungsi Sistem

- Perangkat ESP32 berperan **khusus sebagai unit penerima dan visualisasi status lokal** atas hasil klasifikasi yang dikirim oleh perangkat eksternal (laptop/PC).
- **ESP32 tidak melakukan akuisisi sinyal RF maupun proses deteksi atau klasifikasi jamming secara langsung.**
- Jalur komunikasi antara laptop/PC dan ESP32 menggunakan **USB Serial** pada baud rate **115200 bps** (**tidak menggunakan Wi-Fi maupun Bluetooth**).
- Sistem hanya memvalidasi dan memproses tiga label klasifikasi resmi secara *case-sensitive* (*exact match*):
  - `Normal`
  - `Constant Jamming`
  - `Periodic Jamming`
- Data kosong, pesan yang melebihi batas buffer (`63` karakter), maupun label yang tidak dikenali akan diabaikan dan **tidak** me-reset timer watchdog.
- Apabila modul OLED I2C tidak terdeteksi saat inisialisasi (`mulaiDisplay()`), perangkat mencatat peringatan pada Serial Monitor dan tetap menjalankan pembacaan Serial USB, indikator LED, serta watchdog.

---

## 4. Arsitektur Sistem

Alur kerja sistem dari perangkat pengirim hingga indikator visual lokal:

```text
+-------------------+       USB Serial (115200 bps)       +-------------------------+
|                   |  Label: Normal / Constant Jamming   |                         |
|     Laptop/PC     | -------- / Periodic Jamming ------> |  ESP32 DOIT DevKit V1   |
| (Pengirim Status) |             (akhiran \n)            | (Penerima & Logika I/O) |
+-------------------+                                     +------------+------------+
                                                                       |
                                         +-----------------------------+-----------------------------+
                                         |                                                           |
                                         v                                                           v
                        +---------------------------------+                         +---------------------------------+
                        |  OLED 0.96" SSD1306 (I2C 0x3C)  |                         |         3 Indikator LED         |
                        |   SDA: GPIO 21 | SCL: GPIO 22   |                         | Hijau: 25 | Merah: 26 | Kng: 27 |
                        +---------------------------------+                         +---------------------------------+
```

---

## 5. Daftar Komponen Perangkat Keras

Komponen yang digunakan sesuai dengan rancangan rangkaian dan konfigurasi kode program pada repository:

1. **Mikrokontroler:** ESP32 DOIT DevKit V1 (ESP-WROOM-32)
2. **Layar Display:** OLED 0.96 inci SSD1306 I2C (resolusi `128x64`, alamat I2C `0x3C`)
3. **Indikator Visual LED:**
   - 1 unit LED Hijau (indikator status `Normal`)
   - 1 unit LED Merah (indikator status `Constant Jamming`)
   - 1 unit LED Kuning/Oranye (indikator status `Periodic Jamming`)
4. **Resistor pembatas arus LED** sesuai rangkaian perangkat keras
5. **Kabel USB Data** untuk koneksi USB Serial sekaligus catu daya dari laptop/PC ke ESP32
6. **Laptop/PC** sebagai pengirim label klasifikasi dan host Serial Monitor

---

## 6. Konfigurasi Pin

Pemetaan pin GPIO ESP32 berdasarkan [src/main.ino](src/main.ino) dan [src/display.cpp](src/display.cpp):

| Komponen / Fungsi | Pin / Antarmuka ESP32 | Keterangan |
|---|---|---|
| LED Hijau | `GPIO 25` | Aktif (`HIGH`) saat status `Normal` |
| LED Merah | `GPIO 26` | Aktif (`HIGH`) saat status `Constant Jamming` |
| LED Kuning / Oranye | `GPIO 27` | Aktif (`HIGH`) saat status `Periodic Jamming` |
| OLED I2C `SDA` | `GPIO 21` | Jalur data I2C menuju modul OLED SSD1306 (`0x3C`) |
| OLED I2C `SCL` | `GPIO 22` | Jalur clock I2C menuju modul OLED SSD1306 (`0x3C`) |
| Komunikasi Data & Daya | Port USB (`UART0`) | USB Serial `115200 bps` |

---

## 7. Protokol Komunikasi Serial USB

- **Antarmuka:** USB Serial (UART)
- **Baud Rate:** `115200` bps (`8N1`) dengan `Serial.setTimeout(100)` pada [src/main.ino](src/main.ino)
- **Format Pesan:** Satu label klasifikasi per baris yang diakhiri karakter *newline* (`\n`, kompatibel dengan `\r\n`).
- **Mekanisme Pembacaan ([src/input.cpp](src/input.cpp)):**
  - Pembacaan dilakukan secara **non-blocking** karakter demi karakter di dalam `bacaStatus()` melalui `prosesKarakterSerial()`, sehingga tidak menghambat eksekusi `loop()` maupun pemantauan watchdog.
  - Karakter *null* (`'\0'`) dan *carriage return* (`'\r'`) diabaikan agar kompatibel dengan akhiran baris `\n` maupun `\r\n`.
  - Spasi atau karakter *whitespace* berlebih pada awal dan akhir baris dipangkas otomatis oleh fungsi `rapikanSpasi()`.
  - Data parsial yang belum diakhiri karakter `\n` ditahan di buffer dan belum dikembalikan sebagai status lengkap.
  - Kapasitas buffer baris (`UKURAN_BUFFER_SERIAL`) adalah `64` byte (maksimum `63` karakter pesan ditambah null-terminator). Jika panjang input melampaui batas tersebut, status `BARIS_OVERFLOW` dikembalikan, sisa karakter dibuang hingga `\n`, dan Serial mencetak `"Data terlalu panjang, diabaikan."`.
  - Baris kosong (`""` setelah pemangkasan spasi) diabaikan tanpa mengubah status perangkat.
  - Label di luar tiga label resmi memicu pesan Serial `"Data tidak dikenal, diabaikan."` di [src/main.ino](src/main.ino), tanpa mengubah status OLED/LED dan tanpa me-reset timer watchdog.
  - Modul [src/input.h](src/input.h) dan [src/input.cpp](src/input.cpp) juga menyediakan fungsi `adalahLabelValid()` dan `parseLabelStatus()` untuk validasi serta konversi string label menjadi `enum StatusJamming`.

---

## 8. Penjelasan Tiga Label Klasifikasi

1. **`Normal`**: Kondisi spektrum frekuensi radio maritim berada dalam keadaan aman/normal tanpa indikasi gangguan jamming.
2. **`Constant Jamming`**: Kondisi terdeteksinya gangguan jamming yang dipancarkan secara terus-menerus (*continuous/constant*).
3. **`Periodic Jamming`**: Kondisi terdeteksinya gangguan jamming yang muncul secara berulang pada interval waktu tertentu (*periodic*).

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
| [src/main.ino](src/main.ino) | Program utama (`setup()` dan `loop()`): menginisialisasi Serial `115200` (`=== PBLIF3-PC06 - Jamming Visualizer ===`), pin GPIO LED (`25`, `26`, `27`), dan OLED; memproses input dari `bacaStatus()`; memanggil `tampilkanStatus()`, `aturLED()`, dan `matikanSemuaLED()`; serta menjalankan logika watchdog `5000 ms`. |
| [src/input.h](src/input.h) & [src/input.cpp](src/input.cpp) | Penerimaan data USB Serial non-blocking berbasis buffer `64` byte hingga `\n` (`bacaStatus()`, `prosesKarakterSerial()`, `resetBufferSerial()`) serta validasi dan konversi label (`adalahLabelValid()`, `parseLabelStatus()`). |
| [src/output.h](src/output.h) & [src/output.cpp](src/output.cpp) | Mendefinisikan `enum StatusJamming` (`NORMAL`, `CONSTANT_JAMMING`, `PERIODIC_JAMMING`, `STATUS_TIDAK_DIKENAL`) dan mengonversi nilai status menjadi teks pesan melalui `pesanStatus()`. |
| [src/led.h](src/led.h) & [src/led.cpp](src/led.cpp) | Mendefinisikan struktur `StatusLED` (`hijau`, `merah`, `kuning`) dan pemetaan kondisi nyala ketiga LED melalui fungsi *overload* `indikatorLED(StatusJamming)` dan `indikatorLED(int)`. |
| [src/display.h](src/display.h) & [src/display.cpp](src/display.cpp) | Pengendali tampilan OLED SSD1306 I2C `128x64` (`0x3C`, SDA `GPIO 21`, SCL `GPIO 22`): mencakup `mulaiDisplay()`, `tampilkanNormalOLED()` (header `PEMANTAUAN SPEKTRUM`, ikon bitmap kapal `24x20` piksel, status `NORMAL` / `Status: Aman`, dan footer `VHF Ch: 16 AIS: OK`), `tampilkanConstantJammingOLED()`, `tampilkanPeriodicJammingOLED()`, `tampilkanMenungguSinyal()`, `tampilkanPesan()`, `tampilkanStatusOLED()`, serta cache status layar (`layarAktif`) agar OLED tidak digambar ulang jika tampilan tidak berubah. |
| [tests/test_input.cpp](tests/test_input.cpp) | Pengujian unit logika buffering Serial, `\r\n`, data kosong, data parsial tanpa `\n`, pengiriman berulang, overflow buffer, serta validasi tiga label pada `input.cpp`. |
| [tests/test_led.cpp](tests/test_led.cpp) | Pengujian unit pemetaan `indikatorLED()` untuk kondisi Normal, Constant Jamming, Periodic Jamming, dan Unknown menggunakan `assert`. |
| [tests/test_output.cpp](tests/test_output.cpp) | Pengujian unit teks keluaran `pesanStatus()` menggunakan `assert`. |
| [tests/test_watchdog.cpp](tests/test_watchdog.cpp) | Simulasi logika timeout watchdog 5 detik (kondisi awal, penerimaan sinyal, sebelum 5 detik, tepat/setelah 5 detik, dan pemulihan sinyal). |
| [tests/test_serial_usb.py](tests/test_serial_usb.py) | Skrip Python (`pyserial`) untuk mengirim rangkaian uji label melalui port USB Serial langsung ke ESP32. |
| [platformio.ini](platformio.ini) | Konfigurasi build, upload, Serial Monitor, dan dependensi library PlatformIO untuk `esp32doit-devkit-v1`. |
| [.gitignore](.gitignore) | Mengabaikan direktori hasil kompilasi PlatformIO (`.pio/`) agar tidak ikut ter-commit ke Git. |

---

## 11. Instalasi Software dan Library

### Perangkat Lunak yang Dibutuhkan
1. **Visual Studio Code (VS Code)**
2. **Ekstensi PlatformIO IDE** (`platformio.platformio-ide`, tercantum pada [.vscode/extensions.json](.vscode/extensions.json))
3. **Driver USB-to-UART ESP32** (Silicon Labs CP210x atau CH340, menyesuaikan chip USB-to-Serial pada board ESP32 DOIT DevKit V1)
4. **Python 3 + `pyserial`** *(opsional, hanya diperlukan jika menjalankan skrip pengujian otomatis `tests/test_serial_usb.py`; lingkungan Python bawaan PlatformIO di `.platformio/penv` sudah menyertakan `pyserial`)*

### Library Arduino / PlatformIO
Seluruh library utama dideklarasikan pada `lib_deps` di [platformio.ini](platformio.ini) dan akan diunduh otomatis oleh PlatformIO saat proses build:
- `adafruit/Adafruit GFX Library @ ^1.11.9` *(sudah mencakup font `Fonts/Org_01.h` yang dipakai oleh `src/display.cpp`)*
- `adafruit/Adafruit SSD1306 @ ^2.5.9`
- `Adafruit BusIO` *(terpasang otomatis sebagai dependensi Adafruit GFX/SSD1306)*
- `Wire` *(pustaka I2C bawaan framework Arduino ESP32)*

---

## 12. Cara Konfigurasi, Compile, dan Upload Firmware

1. Pastikan file konfigurasi [platformio.ini](platformio.ini) di root repository berisi pengaturan berikut:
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
   *(Jika perintah `pio` belum terdaftar di `PATH` Windows, jalankan menggunakan path instalasi PlatformIO: `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run`)*
3. **Upload firmware ke ESP32:**
   Hubungkan ESP32 DOIT DevKit V1 ke laptop menggunakan kabel USB data, pastikan port COM terdeteksi (misalnya `COM3`), lalu jalankan:
   ```powershell
   pio run --target upload --upload-port COM3
   ```
   *(Sesuaikan `COM3` dengan port ESP32 pada Device Manager, atau jalankan `pio run --target upload` untuk deteksi port otomatis. Jika proses unggah berhenti di `Connecting...`, tekan dan tahan tombol **`BOOT`** pada board ESP32 selama 1–2 detik.)*
4. **Buka Serial Monitor:**
   ```powershell
   pio device monitor --port COM3 --baud 115200
   ```
   *(Dengan `monitor_eol = LF` dan `monitor_echo = yes` di `platformio.ini`, teks yang diketik tampil di layar dan diakhiri `\n` saat menekan Enter.)*

---

## 13. Pemetaan Status ke OLED dan LED

Berdasarkan implementasi pada [src/output.cpp](src/output.cpp), [src/display.cpp](src/display.cpp), [src/led.cpp](src/led.cpp), dan [src/main.ino](src/main.ino), berikut pemetaan lengkap kondisi sistem terhadap tampilan OLED SSD1306 (`128x64`, alamat I2C `0x3C`, `SDA = GPIO 21`, `SCL = GPIO 22`), ketiga indikator LED, dan keluaran Serial Monitor:

| Kondisi / Input Serial | Header OLED (`y = 0..15`, Zona Kuning) | Konten Utama & Footer OLED (`y = 16..63`, Zona Biru/Cyan) | LED Hijau (`GPIO 25`) | LED Merah (`GPIO 26`) | LED Kuning (`GPIO 27`) | Output Serial Monitor |
|---|---|---|---|---|---|---|
| Awal menyala (`setup()`) / Timeout `>= 5 detik` | `SPEKTRUM MARITIM` (teks menyala di atas latar hitam + garis pemisah `y = 14`) | Konten: `MENUNGGU SINYAL...` & `Belum ada data`<br>Footer: `VHF Ch: 16 AIS: -` | `OFF` | `OFF` | `OFF` | Saat timeout: `Menunggu Sinyal...` |
| `Normal` | Pita kuning penuh dengan teks hitam: `PEMANTAUAN SPEKTRUM` | Konten: Ikon kapal `24x20` px + `NORMAL` & `Status: Aman`<br>Footer: `VHF Ch: 16 AIS: OK` | **`ON`** | `OFF` | `OFF` | `Status: Aman` + status ON/OFF ketiga LED |
| `Constant Jamming` | Pita kuning penuh dengan teks hitam: `PERINGATAN BAHAYA` | Konten: `CONSTANT JAMMING` & `Status: Gangguan`<br>Footer: `VHF Ch: 16 AIS: Terganggu` | `OFF` | **`ON`** | `OFF` | `PERINGATAN: Constant Jamming` + status ON/OFF ketiga LED |
| `Periodic Jamming` | Pita kuning penuh dengan teks hitam: `PERINGATAN WASPADA` | Konten: `PERIODIC JAMMING` & `Status: Gangguan Berkala`<br>Footer: `VHF Ch: 16 AIS: Terganggu` | `OFF` | `OFF` | **`ON`** | `PERINGATAN: Periodic Jamming` + status ON/OFF ketiga LED |
| Baris kosong (`""` / spasi saja) | Tidak berubah | Tidak berubah | Tidak berubah | Tidak berubah | Tidak berubah | *(diabaikan tanpa pesan)* |
| Pesan melebihi `63` karakter (`BARIS_OVERFLOW`) | Tidak berubah | Tidak berubah | Tidak berubah | Tidak berubah | Tidak berubah | `Data terlalu panjang, diabaikan.` |
| Label tidak dikenal | Tidak berubah | Tidak berubah | Tidak berubah | Tidak berubah | Tidak berubah | `Data tidak dikenal, diabaikan.` |

Catatan implementasi visualisasi:
- **Anti-kedip (*anti-flicker*):** [src/display.cpp](src/display.cpp) menyimpan status layar aktif pada variabel `layarAktif`, sehingga OLED tidak menjalankan `clearDisplay()` dan `display.display()` berulang kali apabila label yang diterima sama dengan tampilan yang sudah aktif.
- **Keterbacaan layar `128x64`:** Posisi teks rata tengah dihitung otomatis menggunakan `display.getTextBounds()`. Teks panjang (`Status: Gangguan Berkala` dan `VHF Ch: 16 AIS: Terganggu`) menggunakan font `Org_01` (`Fonts/Org_01.h`) agar muat utuh dalam lebar 128 piksel, sedangkan footer dipisahkan oleh garis horizontal di `y = 51`.
- **Kontrol LED eksklusif:** Fungsi *overload* `indikatorLED(StatusJamming)` dan `indikatorLED(int)` pada [src/led.cpp](src/led.cpp) memastikan hanya satu LED aktif dalam satu waktu, sedangkan `aturLED()` di [src/main.ino](src/main.ino) menulis level `HIGH`/`LOW` secara eksplisit ke ketiga pin (`STATUS_TIDAK_DIKENAL` mematikan seluruh LED).

---

## 14. Mekanisme Watchdog

Mekanisme watchdog pada [src/main.ino](src/main.ino) bekerja sebagai **watchdog sinyal lunak (*software signal timeout*)** berbasis `millis()` untuk mendeteksi terhentinya aliran data valid dari laptop/PC (bukan *hardware reset* `esp_task_wdt`):

1. **Konstanta dan status awal:** Batas waktu ditetapkan `BATAS_WAKTU_SINYAL = 5000` (`5000 ms` / 5 detik). Saat `setup()` berjalan, `sinyalDiterima` bernilai `false`, seluruh LED dimatikan (`matikanSemuaLED()`), OLED menampilkan halaman menunggu (`tampilkanMenungguSinyal()`), dan `statusMenungguDitampilkan` diatur `true`.
2. **Saat label valid diterima di `loop()`:** Hanya label `Normal`, `Constant Jamming`, atau `Periodic Jamming` yang memicu:
   - Pembaruan `waktuSinyalTerakhir = millis()`.
   - Penetapan `sinyalDiterima = true` dan `statusMenungguDitampilkan = false`.
   - Pembaruan tampilan OLED, LED, dan Serial melalui `tampilkanStatus(...)`.
3. **Input tidak valid tidak mereset timer:** Baris kosong, pesan *overflow* (`> 63` karakter), maupun label tidak dikenal tidak memperbarui `waktuSinyalTerakhir`.
4. **Aktivasi kondisi menunggu (`>= 5 detik`):** Apabila `!sinyalDiterima || millis() - waktuSinyalTerakhir >= BATAS_WAKTU_SINYAL` terpenuhi dan `!statusMenungguDitampilkan`:
   - Ketiga LED dimatikan melalui `matikanSemuaLED()`.
   - Serial Monitor mencetak `Menunggu Sinyal...`.
   - OLED menampilkan halaman `MENUNGGU SINYAL...` (`tampilkanMenungguSinyal()`).
   - `statusMenungguDitampilkan` diubah menjadi `true` agar pembaruan kondisi menunggu hanya dijalankan satu kali saat transisi.
5. **Pemulihan otomatis:** Begitu label valid baru kembali diterima melalui USB Serial setelah watchdog aktif, perangkat langsung keluar dari mode menunggu dan memperbarui OLED, LED, serta Serial sesuai label terbaru.

---

## 15. Cara Menjalankan Pengujian Serial USB

### A. Pengujian Manual via Serial Monitor (PlatformIO / Terminal Serial)
1. Upload firmware ke ESP32 DOIT DevKit V1, lalu buka Serial Monitor pada baud rate `115200` dengan akhiran baris **LF (`\n`)** atau **CRLF (`\r\n`)**:
   ```powershell
   pio device monitor --port COM3 --baud 115200
   ```
2. Pastikan pesan pembuka berikut tampil pada Serial Monitor dan seluruh LED mati:
   ```text
   === PBLIF3-PC06 - Jamming Visualizer ===
   MaritimRFmonitor | Visualisasi Status Jamming
   Menunggu data klasifikasi...
   Kirim: Normal, Constant Jamming, atau Periodic Jamming
   ------------------------
   ```
3. Kirim input uji secara bertahap dan amati Serial Monitor, OLED, serta LED:
   - Kirim `Normal` → LED Hijau (`GPIO 25`) menyala; OLED menampilkan header `PEMANTAUAN SPEKTRUM`, ikon kapal, `NORMAL`, `Status: Aman`, dan footer `VHF Ch: 16 AIS: OK`.
   - Kirim `Constant Jamming` → LED Merah (`GPIO 26`) menyala; OLED menampilkan header `PERINGATAN BAHAYA`, `CONSTANT JAMMING`, `Status: Gangguan`, dan footer `VHF Ch: 16 AIS: Terganggu`.
   - Kirim `Periodic Jamming` → LED Kuning (`GPIO 27`) menyala; OLED menampilkan header `PERINGATAN WASPADA`, `PERIODIC JAMMING`, `Status: Gangguan Berkala`, dan footer `VHF Ch: 16 AIS: Terganggu`.
   - Kirim baris kosong (Enter atau spasi saja) → diabaikan tanpa mengubah status OLED/LED dan tanpa me-reset timer watchdog.
   - Kirim label tidak dikenal (misalnya `Jamming Acak` atau `normal`) → Serial mencetak `Data tidak dikenal, diabaikan.`, status aktif tetap bertahan, dan watchdog tidak ter-reset.
   - Kirim teks lebih dari `63` karakter → Serial mencetak `Data terlalu panjang, diabaikan.`, status aktif tetap bertahan.
   - Hentikan pengiriman selama `>= 5 detik` → seluruh LED padam, Serial mencetak `Menunggu Sinyal...`, dan OLED menampilkan header `SPEKTRUM MARITIM`, `MENUNGGU SINYAL...`, `Belum ada data`, serta footer `VHF Ch: 16 AIS: -`.
   - Kirim kembali salah satu label valid setelah timeout → OLED dan LED langsung pulih mengikuti label baru.

### B. Pengujian Terotomasi ke Port Serial ESP32 (`tests/test_serial_usb.py`)
Pastikan ESP32 terhubung pada port serial aktif (misalnya `COM3`) dan `pyserial` tersedia (lingkungan Python PlatformIO sudah menyertakan `pyserial`):
```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" tests/test_serial_usb.py --port COM3 --uji-watchdog
```
Skrip ini mengirimkan rangkaian uji `Normal`, `Constant Jamming`, `Periodic Jamming`, baris kosong, spasi saja, `Jamming Acak`, pengiriman berulang, serta jeda 6 detik + pemulihan `Normal` saat opsi `--uji-watchdog` diberikan.

### C. Pengujian Unit Logika di Desktop C++ (`tests/*.cpp`)
Jika compiler C++ desktop (`g++`) tersedia pada sistem, keempat unit test dapat dikompilasi dan dijalankan dengan perintah berikut:
```powershell
g++ -std=c++17 tests/test_input.cpp src/input.cpp src/output.cpp -o test_input.exe; .\test_input.exe
g++ -std=c++17 tests/test_output.cpp src/output.cpp -o test_output.exe; .\test_output.exe
g++ -std=c++17 tests/test_led.cpp src/led.cpp -o test_led.exe; .\test_led.exe
g++ -std=c++17 tests/test_watchdog.cpp -o test_watchdog.exe; .\test_watchdog.exe
```

---

## 16. Tabel Pengujian dan Hasil Pengujian

> Seluruh hasil di bawah ini dipisahkan secara objektif antara verifikasi yang **benar-benar telah dijalankan dan dapat dibuktikan** dengan pengujian yang **belum dieksekusi langsung** pada lingkungan ini.

### A. Pengujian Build & Kompilasi Firmware
| No | Jenis Pengujian | Lingkungan | Hasil Teramati |
|---|---|---|---|
| 1 | Build firmware PlatformIO (`pio run` untuk `esp32doit-devkit-v1`) | PlatformIO Core `6.2.0` (`espressif32 @ 7.1.3`, `framework-arduinoespressif32`) | **LULUS (`SUCCESS`)** — kompilasi berhasil tanpa error; penggunaan memori `RAM: 6.7%` (`22104` dari `327680` bytes) dan `Flash: 23.2%` (`303961` dari `1310720` bytes), menghasilkan `firmware.bin`. |

### B. Unit Test Logika (`tests/*.cpp`)
| No | Berkas Uji | Cakupan Pengujian | Status Eksekusi Saat Ini |
|---|---|---|---|
| 1 | [tests/test_input.cpp](tests/test_input.cpp) | Penerimaan `Normal`, `Constant Jamming`, `Periodic Jamming`, `\r\n`, data kosong, label tidak dikenal, data parsial tanpa `\n`, pengiriman berulang, dan proteksi *overflow* (`> 63` karakter) dengan `assert` | **Belum Dieksekusi** *(compiler C++ desktop seperti `g++`/`clang++` belum terpasang pada lingkungan ini; kode uji sudah tersedia dan siap dijalankan)* |
| 2 | [tests/test_output.cpp](tests/test_output.cpp) | Pemetaan enum `StatusJamming` ke string pesan melalui `pesanStatus()` dengan `assert(strcmp(...) == 0)` | **Belum Dieksekusi** *(compiler C++ desktop tidak tersedia pada lingkungan ini)* |
| 3 | [tests/test_led.cpp](tests/test_led.cpp) | Pemetaan `indikatorLED()` untuk 4 kondisi (`0`, `1`, `2`, `99`) dengan `assert` | **Belum Dieksekusi** *(compiler C++ desktop tidak tersedia pada lingkungan ini)* |
| 4 | [tests/test_watchdog.cpp](tests/test_watchdog.cpp) | Simulasi logika timeout `5000 ms` (kondisi awal, sinyal masuk, sebelum 5 detik, tepat/setelah 5 detik, dan pemulihan sinyal) dengan `assert` | **Belum Dieksekusi** *(compiler C++ desktop tidak tersedia; logika pada file uji masih berupa simulasi lokal terpisah dari `src/main.ino`)* |

### C. Pengujian Fungsional Perangkat Keras & Serial USB
| No | Skenario Pengujian | Ekspektasi Sistem | Status Pengujian Langsung |
|---|---|---|---|
| 1 | Pengiriman label `Normal` via USB Serial (`115200`) | OLED: header `PEMANTAUAN SPEKTRUM`, ikon kapal, `NORMAL`, `Status: Aman`, footer `VHF Ch: 16 AIS: OK`; LED Hijau (`GPIO 25`) `ON`; Merah & Kuning `OFF` | **Belum Dieksekusi Langsung di Sesi Ini** *(memerlukan koneksi langsung ke hardware ESP32 + OLED + LED)* |
| 2 | Pengiriman label `Constant Jamming` via USB Serial | OLED: header `PERINGATAN BAHAYA`, `CONSTANT JAMMING`, `Status: Gangguan`, footer `VHF Ch: 16 AIS: Terganggu`; LED Merah (`GPIO 26`) `ON`; Hijau & Kuning `OFF` | **Belum Dieksekusi Langsung di Sesi Ini** |
| 3 | Pengiriman label `Periodic Jamming` via USB Serial | OLED: header `PERINGATAN WASPADA`, `PERIODIC JAMMING`, `Status: Gangguan Berkala`, footer `VHF Ch: 16 AIS: Terganggu`; LED Kuning (`GPIO 27`) `ON`; Hijau & Merah `OFF` | **Belum Dieksekusi Langsung di Sesi Ini** |
| 4 | Pengiriman data kosong (`\n` atau spasi) | Diabaikan tanpa pesan; OLED, LED, dan timer watchdog tidak berubah | **Belum Dieksekusi Langsung di Sesi Ini** |
| 5 | Pengiriman pesan `> 63` karakter | Serial mencetak `Data terlalu panjang, diabaikan.`; status aktif dan timer watchdog tidak berubah | **Belum Dieksekusi Langsung di Sesi Ini** |
| 6 | Pengiriman label tidak dikenal | Serial mencetak `Data tidak dikenal, diabaikan.`; status aktif dan timer watchdog tidak berubah | **Belum Dieksekusi Langsung di Sesi Ini** |
| 7 | Jeda tanpa data valid `>= 5 detik` dan pemulihan sinyal | Setelah 5 detik: ketiga LED mati, Serial mencetak `Menunggu Sinyal...`, OLED menampilkan `SPEKTRUM MARITIM` / `MENUNGGU SINYAL...` / `Belum ada data`; saat label valid dikirim lagi, tampilan dan LED langsung pulih | **Belum Dieksekusi Langsung di Sesi Ini** |

---

## 17. Keterbatasan Sistem dan Pengembangan Selanjutnya

### Keterbatasan Saat Ini
1. **Validasi label bersifat *case-sensitive* dan *exact match*:** Perangkat pengirim pada laptop/PC wajib mengirim teks persis `Normal`, `Constant Jamming`, atau `Periodic Jamming` yang diakhiri `\n` (atau `\r\n`).
2. **Batas panjang pesan Serial `63` karakter:** Sesuai kapasitas `UKURAN_BUFFER_SERIAL = 64` pada [src/input.h](src/input.h) dan [src/input.cpp](src/input.cpp), baris yang lebih panjang akan ditandai *overflow* dan dibuang sampai `\n`.
3. **Komunikasi data klasifikasi satu arah (PC → ESP32):** ESP32 menampilkan log status ke Serial Monitor, namun belum menerapkan protokol balasan terstruktur (*acknowledgement* ACK/NACK) untuk diproses oleh aplikasi pengirim.
4. **Keterbatasan warna panel OLED SSD1306 `128x64` dual-color:** Panel OLED hanya mendukung piksel 1-bit (`ON`/`OFF`) dengan warna fisik tetap (kuning pada `y = 0..15` dan biru/cyan pada `y = 16..63`), sehingga variasi warna RGB penuh tidak dapat ditampilkan dan warna peringatan pada zona atas direpresentasikan melalui inversi teks hitam di atas pita kuning menyala.
5. **Unit test watchdog masih berupa simulasi lokal:** [tests/test_watchdog.cpp](tests/test_watchdog.cpp) belum memanggil langsung fungsi dari `src/` karena logika timer timeout berada langsung di dalam `loop()` pada [src/main.ino](src/main.ino).
6. **Eksekusi runtime unit test desktop dan uji Serial USB fisik belum terverifikasi** pada tahap pembaruan dokumentasi ini (baru kompilasi firmware `pio run` yang telah dibuktikan lulus).

### Pengembangan Selanjutnya
1. Memasang compiler C++ desktop (`g++`) untuk mengeksekusi seluruh unit test pada folder `tests/` serta menjalankan pengujian langsung pada perangkat keras ESP32 menggunakan [tests/test_serial_usb.py](tests/test_serial_usb.py) dan Serial Monitor.
2. Mengekstrak logika watchdog dari [src/main.ino](src/main.ino) ke modul tersendiri agar [tests/test_watchdog.cpp](tests/test_watchdog.cpp) dapat menguji kode produksi secara langsung, serta menyesuaikan konfigurasi `pio test` bila diperlukan.
3. Melakukan uji ketahanan portabel menggunakan powerbank serta pengukuran konsumsi arus dan daya perangkat (saat kondisi menunggu dan saat OLED + LED menyala).
4. Menambahkan pencatatan waktu/timestamp kejadian jamming apabila dibutuhkan pada integrasi sistem lanjutan.
