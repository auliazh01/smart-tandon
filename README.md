# Smart Tandon

Tiga proyek Arduino dalam satu sketch Arduino Uno untuk tandon air pintar:

1. **Pompa otomatis** — sensor ultrasonik HC-SR04 membaca level air, relay menyalakan pompa mini DC saat air rendah.
2. **Tutup tandon otomatis** — sensor hujan + servo: saat hujan tutup dibuka untuk menampung air hujan (LED merah), saat kering tutup ditutup (LED hijau).
3. **pH meter** — sensor PH-4502C dan LCD 16x2 I2C menampilkan pH, level air, dan status pompa.

## Hardware
Arduino Uno, HC-SR04, modul relay, pompa mini DC, sensor hujan (raindrop), servo SG90, LED merah dan hijau, sensor pH PH-4502C, LCD 16x2 I2C.

Wiring lengkap dan catatan bentrok pin ada di komentar paling atas sketch. Pompa wajib memakai adaptor sendiri lewat relay, jangan dari pin Arduino.

## Cara pakai
Upload `smart-tandon-gabungan.ino` ke Arduino Uno lewat Arduino IDE, rakit sesuai wiring di komentar sketch, lalu kalibrasi sensor pH memakai cairan buffer pH 7 dan pH 4 sebelum dipakai.
