# Pelembap Udara Otomatis — ESP32 + DHT22 + Mist Maker Ultrasonik

Bangun pagi tenggorokan gatal karena udara kamar kering? Alat kecil ini
menjaga kelembapan kamarmu sendiri: DHT22 membaca kelembapan, begitu turun
di bawah 40%, mist maker ultrasonik menyala dan mengubah air jadi kabut
dingin. Begitu kelembapan naik melewati 55%, kabut mati sendiri. Histeresis
dua ambang itu mencegah relay cetak-cetek di sekitar satu angka.

Video penjelasan (60 detik):
https://youtube.com/shorts/jxNH5Eaw1kc

Video tutorial lengkap:
https://www.youtube.com/watch?v=ElnqiNFSWVs

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| DHT22 | Sensor suhu + kelembapan |
| Modul relay 1 channel | Aktif LOW, 10A 250V |
| Mist maker ultrasonik 5V | Modul penghasil kabut (USB) + wadah air |
| LCD 16x2 I2C (0x27) | Tampil RH, suhu, dan status mist |
| LED hijau | Menyala saat mist maker ON (seri 220 Ω ke GND) |
| Adaptor 5V USB 2A | Catu daya mist maker, LCD, dan relay |

## Wiring

| Dari | Ke |
|---|---|
| DHT22 DATA | ESP32 GPIO4 |
| DHT22 VCC | ESP32 3V3 |
| DHT22 GND | GND |
| LCD SDA / SCL | Bus I2C (GPIO21 / GPIO22) |
| LCD VCC | 5V adaptor |
| Relay IN | ESP32 GPIO26 (aktif LOW) |
| Relay VCC | 5V adaptor |
| Relay COM | 5V adaptor |
| Relay NO | Mist maker VCC (5V) |
| Mist maker GND | GND |
| LED hijau | ESP32 GPIO2 (seri 220 Ω ke GND) |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

1. ESP32 membaca DHT22 tiap 2 detik (batas minimal sensor ini).
2. RH di bawah 40% → relay aktif (LOW), mist maker menyala, kabut dingin
   keluar, LED hijau menyala, LCD tampil "Mist: ON - kabut".
3. RH naik melewati 55% → relay lepas, mist maker mati, LCD tampil
   "Mist: OFF - cukup".
4. Di antara 40% dan 55%, alat mempertahankan state sebelumnya
   (histeresis) supaya relay tidak cetak-cetek.
5. Kalau DHT22 gagal dibaca, LCD tampil "DHT22: baca gagal" dan alat
   menunggu bacaan berikutnya tanpa mengubah output.

## Peringatan

- Mist maker 5V ditenagai lewat relay dari adaptor USB sendiri.
  JANGAN dari pin 5V ESP32 langsung — arusnya bisa melebihi batas pin.
- Jangan biarkan mist maker menyala tanpa air di wadahnya; modul
  ultrasonik bisa rusak bila kering.
- Kabut yang keluar itu air biasa (bukan uap panas) — aman disentuh,
  tapi jangan arahkan langsung ke perangkat elektronik.

## Konfigurasi (di awal sketch)

- `RH_NYALA_BAWAH` (40.0) — persen RH, mist maker menyala di bawah angka ini.
- `RH_MATI_ATAS` (55.0) — persen RH, mist maker mati di atas angka ini.
- `INTERVAL_BACA_MS` (2000) — jeda baca DHT22, minimal 2 detik (datasheet).
- `PIN_DHT22` (4), `PIN_RELAY` (26), `PIN_LED` (2),
  `PIN_SDA` (21), `PIN_SCL` (22), `ALAMAT_LCD` (0x27).

## Library yang dibutuhkan

| Library | Versi | Keterangan |
|---|---|---|
| DHT sensor library | 1.4.7 | Sensor DHT22 |
| Adafruit Unified Sensor | 1.1.15 | Dependensi DHT |
| LiquidCrystal_I2C | 1.1.2 | LCD 16x2 I2C |

Semua library di atas juga tersedia sebagai ZIP di folder [`libraries/`](libraries/)
— install lewat Arduino IDE: Sketch → Include Library → Add .ZIP Library.

## Compile

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 PelembapUdaraOtomatis
```

Terverifikasi 10 Des 2026: sketch 317.933 byte (24% flash),
RAM 24.656 byte (7%), ESP32 core 4.0.0.

## Lisensi

MIT — lihat [LICENSE](LICENSE).
