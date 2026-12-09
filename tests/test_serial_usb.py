"""Skrip pengujian komunikasi USB Serial MaritimRFmonitor (115200 bps).

Menjalankan pengiriman 6 skenario uji ke ESP32 melalui USB Serial:
1. Normal
2. Constant Jamming
3. Periodic Jamming
4. Data kosong
5. Label tidak dikenal
6. Pengiriman data berulang + jeda watchdog (opsional --uji-watchdog)

Contoh penggunaan:
    python tests/test_serial_usb.py --port COM3
    python tests/test_serial_usb.py --port COM3 --uji-watchdog
"""

import argparse
import sys
import time

try:
    import serial
except ImportError:
    print(
        "Modul 'pyserial' belum terpasang.\n"
        "Pasang dengan: pip install pyserial\n"
        "Atau gunakan PlatformIO Serial Monitor secara manual (baud 115200)."
    )
    sys.exit(1)


def baca_respon(ser: "serial.Serial", durasi_detik: float = 0.8) -> None:
    """Membaca dan mencetak seluruh baris respons dari ESP32 selama durasi tertentu."""
    batas = time.monotonic() + durasi_detik
    while time.monotonic() < batas:
        if ser.in_waiting > 0:
            baris = ser.readline().decode("utf-8", errors="replace").rstrip("\r\n")
            if baris:
                print(f"  [ESP32] {baris}")
        else:
            time.sleep(0.05)


def kirim_baris(ser: "serial.Serial", payload: str, label_uji: str, jeda: float = 1.0) -> None:
    """Mengirim satu pesan berakhiran newline ke ESP32 dan membaca responsnya."""
    tampilan = repr(payload)
    print(f"\n[UJI] {label_uji} -> kirim: {tampilan}")
    ser.write((payload + "\n").encode("utf-8"))
    ser.flush()
    baca_respon(ser, jeda)


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Pengujian komunikasi USB Serial ESP32 MaritimRFmonitor"
    )
    parser.add_argument("--port", required=True, help="Port serial ESP32 (misal: COM3 atau /dev/ttyUSB0)")
    parser.add_argument("--baud", type=int, default=115200, help="Baud rate serial (default: 115200)")
    parser.add_argument(
        "--uji-watchdog",
        action="store_true",
        help="Tunggu 6 detik setelah pengujian untuk memverifikasi watchdog 5 detik dan pemulihan",
    )
    args = parser.parse_args()

    print(f"Membuka port {args.port} pada {args.baud} bps...")
    with serial.Serial(args.port, args.baud, timeout=0.2) as ser:
        # ESP32 DOIT DevKit V1 umumnya reset saat port dibuka; tunggu pesan boot selesai
        time.sleep(2.0)
        baca_respon(ser, 1.0)

        kirim_baris(ser, "Normal", "01. Label Normal")
        kirim_baris(ser, "Constant Jamming", "02. Label Constant Jamming")
        kirim_baris(ser, "Periodic Jamming", "03. Label Periodic Jamming")
        kirim_baris(ser, "", "04. Data kosong (baris kosong)")
        kirim_baris(ser, "   ", "04b. Data kosong (spasi saja)")
        kirim_baris(ser, "Jamming Acak", "05. Label tidak dikenal")

        print("\n[UJI] 06. Pengiriman data berulang")
        for label in ("Normal", "Constant Jamming", "Periodic Jamming", "Normal"):
            kirim_baris(ser, label, f"Berulang ({label})", jeda=0.8)

        if args.uji_watchdog:
            print("\n[UJI] 07. Menunggu 6 detik tanpa data untuk menguji watchdog 5 detik...")
            baca_respon(ser, 6.0)
            kirim_baris(ser, "Normal", "08. Pemulihan setelah watchdog aktif")

    print("\nPengujian Serial USB selesai.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
