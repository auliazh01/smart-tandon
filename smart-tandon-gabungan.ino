// Smart Tandon — gabungan 3 proyek Arduino 9 Des 2026 (satu Arduino Uno)
//   1) Pompa otomatis isi tandon: HC-SR04 + relay + pompa mini DC
//   2) Tutup tandon otomatis: sensor hujan + servo + LED merah/hijau
//      Logika yang dipakai: HUJAN = BUKA (isi air
//      hujan, LED merah), KERING = TUTUP (LED hijau). Bukan sebaliknya.
//   3) pH meter: PH-4502C + LCD 16x2 I2C (tampil pH, level air, status pompa)
//
// BENTROK PIN YANG DISELESAIKAN DI SINI:
//   Kode pompa lama: HC-SR04 Trig = D9. Kode tutup lama: LED hijau = D9.
//   Kalau dua kode itu digabung apa adanya, Trig dan LED hijau berebut D9.
//   Di sketch ini Trig PINDAH ke D3; LED hijau tetap D9. Yang lain tidak berubah.
//
// WIRING (Arduino Uno)
//   Raindrop DO  -> D2   (LOW = hujan, HIGH = kering)
//   Servo SG90   -> D6   (merah 5V, coklat GND, kuning D6)
//   Relay IN     -> D7   (modul relay aktif LOW; LOW = pompa nyala)
//   LED merah    -> D8   (resistor 220 ohm di kaki panjang)
//   LED hijau    -> D9   (resistor 220 ohm di kaki panjang)
//   HC-SR04 Trig -> D3   (PINDAH dari D9 — lihat catatan bentrok di atas)
//   HC-SR04 Echo -> D10
//   LCD SDA -> A4, SCL -> A5 (alamat 0x27, kalau kosong coba 0x3F)
//   PH-4502C Po -> A0 (V+ 5V, G GND; Do/To tidak dipakai)
// POWER: pompa WAJIB adaptor sendiri lewat relay (jangan dari pin Arduino).
//   Servo sebaiknya juga adaptor 5V sendiri, GND digabung ke GND Arduino,
//   supaya relai + servo + LCD tidak bikin tegangan Uno drop.
//
// TERKOMPILASI 9 Des 2026 (arduino-cli, Arduino AVR Boards 1.8.8, Uno):
// 10.376 byte (32%) flash, 768 byte (37%) RAM. BELUM DIUJI DI HARDWARE.
// Kalibrasi pH tetap wajib: celup buffer pH 7, baca Volt
// di Serial Monitor, samakan voltage7; lalu cek buffer pH 4 dan atur slope.

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo servoTutup;

const int PIN_HUJAN     = 2;   // DO sensor hujan
const int PIN_TRIG      = 3;   // HC-SR04 Trig (pindah dari D9)
const int PIN_SERVO     = 6;
const int PIN_RELAY     = 7;   // aktif LOW
const int PIN_LED_MERAH = 8;
const int PIN_LED_HIJAU = 9;
const int PIN_ECHO      = 10;  // HC-SR04 Echo
const int PIN_PH        = A0;  // PH-4502C Po

const int SUDUT_TUTUP = 0;
const int SUDUT_BUKA  = 90;

// Jarak sensor ke permukaan air (sensor di atas tandon, menghadap ke bawah)
const int BATAS_NYALA = 25;    // cm, air rendah -> pompa NYALA
const int BATAS_MATI  = 12;    // cm, air penuh -> pompa MATI

// Kalibrasi pH (isi dari hasil kalibrasi buffer, lihat header)
float voltage7 = 2.5;          // tegangan saat pH 7
float slope    = 0.18;         // volt per 1 pH

int  sudutSekarang = SUDUT_TUTUP;
bool sedangTutup   = true;
bool pompaNyala    = false;

float bacaJarak() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long durasi = pulseIn(PIN_ECHO, HIGH, 30000);
  if (durasi == 0) return -1;  // sensor tidak membaca
  return durasi * 0.034 / 2;   // hasil dalam cm
}

void gerakServo(int target) {
  if (target > sudutSekarang) {
    for (int i = sudutSekarang; i <= target; i++) {
      servoTutup.write(i);
      delay(15);
    }
  } else {
    for (int i = sudutSekarang; i >= target; i--) {
      servoTutup.write(i);
      delay(15);
    }
  }
  sudutSekarang = target;
}

// Rata-rata 10x biar bacaan pH stabil; volt dikembalikan lewat voltOut
float bacaPH(float &voltOut) {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(PIN_PH);
    delay(10);
  }
  float avg = sum / 10.0;
  voltOut = avg * 5.0 / 1024.0;
  float ph = 7.0 + (voltage7 - voltOut) / slope;
  return constrain(ph, 0, 14);
}

void setup() {
  Serial.begin(9600);

  pinMode(PIN_HUJAN, INPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_LED_MERAH, OUTPUT);
  pinMode(PIN_LED_HIJAU, OUTPUT);

  digitalWrite(PIN_RELAY, HIGH);  // relay aktif LOW: HIGH = pompa mati

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Tandon");
  lcd.setCursor(0, 1);
  lcd.print("Siap...");
  delay(2000);
  lcd.clear();

  servoTutup.attach(PIN_SERVO);
  servoTutup.write(SUDUT_TUTUP);  // awal: tutup (kering)

  digitalWrite(PIN_LED_HIJAU, HIGH);
  digitalWrite(PIN_LED_MERAH, LOW);
}

void loop() {
  // --- 1) Pompa otomatis (histeresis: 25 cm nyala, 12 cm mati) ---
  float jarak = bacaJarak();
  if (jarak > 0) {
    if (!pompaNyala && jarak >= BATAS_NYALA) {
      pompaNyala = true;
      digitalWrite(PIN_RELAY, LOW);
      Serial.println("Pompa NYALA - air rendah");
    } else if (pompaNyala && jarak <= BATAS_MATI) {
      pompaNyala = false;
      digitalWrite(PIN_RELAY, HIGH);
      Serial.println("Pompa MATI - air penuh");
    }
  } else {
    Serial.println("Sensor jarak tidak terbaca - pompa tidak diubah");
  }

  // --- 2) Tutup tandon: hujan = buka, kering = tutup ---
  int hujan = digitalRead(PIN_HUJAN);  // LOW = hujan, HIGH = kering
  if (hujan == LOW && sedangTutup) {
    delay(1000);  // konfirmasi 1 detik, biar cipratan sebentar tidak buka
    if (digitalRead(PIN_HUJAN) == LOW) {
      Serial.println("Hujan! Membuka tandon, isi air hujan...");
      gerakServo(SUDUT_BUKA);
      digitalWrite(PIN_LED_MERAH, HIGH);
      digitalWrite(PIN_LED_HIJAU, LOW);
      sedangTutup = false;
    }
  } else if (hujan == HIGH && !sedangTutup) {
    delay(2000);  // tunggu 2 detik kering dulu baru tutup
    if (digitalRead(PIN_HUJAN) == HIGH) {
      Serial.println("Kering. Menutup tandon...");
      gerakServo(SUDUT_TUTUP);
      digitalWrite(PIN_LED_MERAH, LOW);
      digitalWrite(PIN_LED_HIJAU, HIGH);
      sedangTutup = true;
    }
  }

  // --- 3) pH + tampilkan di LCD ---
  float volt;
  float ph = bacaPH(volt);

  char baris1[17], baris2[17];
  int jarakTampil = (jarak > 0) ? (int)jarak : 0;
  if (jarakTampil > 99) jarakTampil = 99;
  // Baris 1: "pH:7.0 Lv:18cm" (16 karakter pas)
  snprintf(baris1, sizeof(baris1), "pH:%.1f Lv:%2dcm", ph, jarakTampil);
  // Baris 2: "Pompa:ON Tutup" / "Pompa:OFF Buka"
  snprintf(baris2, sizeof(baris2), "Pompa:%s %s",
           pompaNyala ? "ON" : "OFF",
           sedangTutup ? "Tutup" : "Buka");
  // Kosongkan dulu tiap baris: panjang teks berubah-ubah (pH 7.0 vs 12.3,
  // "ON Tutup" vs "OFF Buka"), kalau tidak, sisa karakter lama tertinggal.
  lcd.setCursor(0, 0);
  lcd.print("                ");
  lcd.setCursor(0, 0);
  lcd.print(baris1);
  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(baris2);

  Serial.print("pH: ");
  Serial.print(ph, 2);
  Serial.print("  Volt: ");
  Serial.print(volt, 3);
  Serial.print("  Jarak: ");
  Serial.print(jarak, 1);
  Serial.println(" cm");

  delay(500);
}
