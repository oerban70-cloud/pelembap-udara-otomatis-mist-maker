/*
 * Video YouTube (Short): https://youtube.com/shorts/jxNH5Eaw1kc
 * Video tutorial lengkap: https://www.youtube.com/watch?v=ElnqiNFSWVs
 * Channel: Sagalana — https://www.youtube.com/@sagalana8347
 */
/*
  Pelembap Udara Otomatis — ESP32 + DHT22 + Relay + Mist Maker Ultrasonik + LCD I2C
  =================================================================================
  Masalah : udara kamar kering bikin tenggorokan gatal tiap bangun pagi.
  Solusi  : DHT22 membaca kelembapan relatif (RH). Begitu RH turun di bawah
            ambang bawah, relay aktif dan mist maker ultrasonik 5V mengubah
            air jadi kabut dingin. Begitu RH naik melewati ambang atas,
            mist maker mati. Histeresis mencegah relay cetak-cetek di
            sekitar satu angka.

  Wiring (HARUS sama dengan schematic.png):
    DHT22 DATA  -> ESP32 GPIO4  (modul DHT22 3 pin: VCC 3V3, DATA, GND)
    DHT22 VCC   -> ESP32 3V3
    Relay IN    -> ESP32 GPIO26 (relay aktif LOW)
    Relay VCC   -> 5V adaptor (bukan dari pin ESP32)
    Relay COM   -> 5V adaptor
    Relay NO    -> Mist maker VCC (5V USB)
    Mist maker GND -> GND
    LCD I2C SDA -> ESP32 GPIO21
    LCD I2C SCL -> ESP32 GPIO22
    LCD VCC     -> 5V adaptor, alamat I2C 0x27
    LED hijau   -> ESP32 GPIO2 (anoda, seri resistor 220 ohm ke GND)
    Semua GND   -> digabung

  Peringatan:
    - Mist maker 5V ditenagai lewat relay dari adaptor USB sendiri.
      JANGAN dari pin 5V ESP32 langsung — arusnya bisa melebihi batas pin.
    - Jangan biarkan mist maker menyala tanpa air di wadahnya (modul
      ultrasonik bisa rusak bila kering).
    - DHT22 hanya boleh dibaca tiap 2 detik (sesuai datasheet).

  Library yang dibutuhkan:
    DHT sensor library 1.4.7, Adafruit Unified Sensor 1.1.15,
    LiquidCrystal_I2C 1.1.2 (semua sudah terinstal, ZIP ada di folder
    libraries/ repo ini).
*/

#include <DHT.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>

// ---------- Konfigurasi pin ----------
const uint8_t PIN_DHT22 = 4;    // DATA sensor DHT22
const uint8_t PIN_RELAY = 26;   // IN modul relay (aktif LOW)
const uint8_t PIN_LED = 2;      // LED hijau indikator mist ON
const uint8_t PIN_SDA = 21;     // bus I2C LCD
const uint8_t PIN_SCL = 22;     // bus I2C LCD

// ---------- Konfigurasi ambang + waktu ----------
// Histeresis: mist ON di bawah 40% RH, mist OFF di atas 55% RH.
const float RH_NYALA_BAWAH = 40.0;  // persen, mist maker menyala
const float RH_MATI_ATAS = 55.0;    // persen, mist maker mati
// DHT22 butuh jeda minimal 2 detik antar pembacaan (datasheet).
const unsigned long INTERVAL_BACA_MS = 2000;
const uint8_t ALAMAT_LCD = 0x27;    // alamat I2C LCD 16x2

// ---------- Objek ----------
DHT dht(PIN_DHT22, DHT22);
LiquidCrystal_I2C lcd(ALAMAT_LCD, 16, 2);

// ---------- State ----------
bool mistMenyala = false;
float kelembapanTerakhir = NAN;  // NAN = belum ada bacaan valid
float suhuTerakhir = NAN;
unsigned long waktuBacaBerikutnya = 0;

// ---------- Fungsi ----------

// Baca DHT22. Kembalikan true bila bacaan valid, false bila gagal.
bool bacaSensor() {
  float rh = dht.readHumidity();
  float suhu = dht.readTemperature();
  if (isnan(rh) || isnan(suhu)) {
    return false;
  }
  kelembapanTerakhir = rh;
  suhuTerakhir = suhu;
  return true;
}

// Terapkan histeresis: nyala di bawah ambang bawah, mati di atas ambang atas,
// di antara keduanya pertahankan state sebelumnya.
void aturMistMaker() {
  if (isnan(kelembapanTerakhir)) {
    return;  // belum ada bacaan valid, jangan ubah output
  }
  if (!mistMenyala && kelembapanTerakhir < RH_NYALA_BAWAH) {
    mistMenyala = true;
  } else if (mistMenyala && kelembapanTerakhir >= RH_MATI_ATAS) {
    mistMenyala = false;
  }
  // Relay aktif LOW: LOW = kontak tertutup (mist ON), HIGH = mist OFF.
  digitalWrite(PIN_RELAY, mistMenyala ? LOW : HIGH);
  digitalWrite(PIN_LED, mistMenyala ? HIGH : LOW);
}

// Tampilkan RH, suhu, dan status mist di LCD 16x2.
void tampilkanLcd() {
  lcd.clear();
  if (isnan(kelembapanTerakhir)) {
    lcd.setCursor(0, 0);
    lcd.print("DHT22: baca gagal");
    lcd.setCursor(0, 1);
    lcd.print("cek kabel DATA");
    return;
  }
  lcd.setCursor(0, 0);
  lcd.print("RH ");
  lcd.print(kelembapanTerakhir, 0);
  lcd.print("%  ");
  lcd.print(suhuTerakhir, 1);
  lcd.print("C");
  lcd.setCursor(0, 1);
  if (mistMenyala) {
    lcd.print("Mist: ON - kabut");
  } else {
    lcd.print("Mist: OFF - cukup");
  }
}

// Tampilkan status yang sama ke Serial Monitor (debug).
void tampilkanSerial() {
  Serial.print("RH: ");
  Serial.print(kelembapanTerakhir, 1);
  Serial.print(" %  Suhu: ");
  Serial.print(suhuTerakhir, 1);
  Serial.print(" C  Mist: ");
  Serial.println(mistMenyala ? "ON" : "OFF");
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, HIGH);  // relay aktif LOW -> mulai dari OFF
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  Wire.begin(PIN_SDA, PIN_SCL);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Pelembap Udara");
  lcd.setCursor(0, 1);
  lcd.print("mulai baca DHT22");

  dht.begin();
  Serial.println("Pelembap udara otomatis siap.");
  Serial.println("Mist ON di bawah 40% RH, OFF di atas 55% RH.");
}

void loop() {
  unsigned long sekarang = millis();
  if (sekarang >= waktuBacaBerikutnya) {
    waktuBacaBerikutnya = sekarang + INTERVAL_BACA_MS;
    if (bacaSensor()) {
      aturMistMaker();
      tampilkanLcd();
      tampilkanSerial();
    } else {
      Serial.println("DHT22: baca gagal, coba lagi 2 detik.");
      tampilkanLcd();
    }
  }
}
