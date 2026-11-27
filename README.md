# 🌱 Smart Garden IoT System (ESP32 + MQTT)

Sistem pemantauan dan kontrol otomatis berbasis IoT untuk kebun pintar (*Smart Garden*) menggunakan mikrokontroler **ESP32**. Proyek ini membaca data suhu, kelembaban udara, serta kelembaban tanah secara *real-time*, lalu mengirimkannya melalui protokol **MQTT** (Shiftr.io) serta memungkinkan kontrol pompa air secara jarak jauh.

---

## ✨ Fitur Utama

* **Monitoring Lingkungan:** Membaca suhu (°C) dan kelembaban udara (%) menggunakan sensor **DHT22**.
* **Monitoring Kelembaban Tanah:** Membaca nilai analog kelembaban tanah menggunakan *Capacitive Soil Moisture Sensor* melalui jalur **ADC1** (`GPIO 34`) yang stabil saat koneksi Wi-Fi aktif.
* **Efisiensi Pengiriman Data:** Data suhu dan kelembaban udara hanya dipublikasikan ke broker MQTT apabila terjadi perubahan nilai dari pembacaan sebelumnya.
* **Kontrol Pompa Jarak Jauh:** Mengendalikan aktuator *Relay* (pompa air) secara *real-time* melalui perintah *topic* MQTT.
* **Indikator Status Visual (LED RGB):**
  * 🔴 **Merah:** Menghubungkan ke jaringan Wi-Fi.
  * 🟢 **Hijau:** Wi-Fi terhubung, sedang menghubungkan ke Broker MQTT.
  * 🔵 **Biru:** Sistem terhubung penuh (Wi-Fi & MQTT aktif) dan siap beroperasi.
* **Auto-Reconnect:** Otomatis menyambungkan kembali koneksi Wi-Fi dan MQTT jika terputus.

---

## 🛠️ Perangkat Keras & Pinout

### Komponen yang Dibutuhkan
* 1x Board Mikrokontroler **ESP32**
* 1x Sensor Suhu & Kelembaban **DHT22**
* 1x **Capacitive Soil Moisture Sensor**
* 1x Modul **Relay 1-Channel** (Active Low)
* 1x **LED RGB** (Common Cathode) + Resistor 220Ω

### Konfigurasi Pin GPIO

| Komponen / Fungsi | Pin ESP32 (GPIO) | Mode | Keterangan |
| :--- | :---: | :---: | :--- |
| **LED RGB (Merah)** | `GPIO 27` | `OUTPUT` | Indikator koneksi Wi-Fi |
| **LED RGB (Hijau)** | `GPIO 26` | `OUTPUT` | Indikator koneksi MQTT |
| **LED RGB (Biru)** | `GPIO 25` | `OUTPUT` | Indikator sistem online |
| **Modul Relay (Pompa)** | `GPIO 16` | `OUTPUT` | `LOW` = Pompa Nyala, `HIGH` = Pompa Mati |
| **Sensor DHT22** | `GPIO 17` | `INPUT` | Pembacaan suhu & kelembaban udara |
| **Soil Moisture Sensor**| `GPIO 34` | `ANALOG (ADC1)` | Pembacaan kadar air tanah (`threshold: 2500`) |

---

## 📚 Prasyarat & Library

Pastikan **Arduino IDE** sudah terpasang *board package* **ESP32 by Espressif Systems**, serta instal beberapa *library* berikut melalui **Library Manager**:

1. **`MQTT`** oleh Joel Gaehwiler (`256dpi/arduino-mqtt`)
2. **`NusabotSimpleTimer`** oleh Nusabot
3. **`DHT sensor library for ESPx`** (`DHTesp`) oleh beegee_tokyo

---

## 📡 Struktur Topik MQTT

Sistem ini menggunakan broker **`kebunpintar.cloud.shiftr.io`** dengan struktur topik sebagai berikut:

### Publish (ESP32 ➔ Broker)

| Topik | Tipe Data | Interval / Kondisi | Deskripsi |
| :--- | :---: | :--- | :--- |
| `uma/dhtSuhu` | `Float` | Setiap 5 detik (jika nilai berubah) | Data suhu udara dalam Celcius |
| `uma/dhtKelembaban` | `Float` | Setiap 5 detik (jika nilai berubah) | Data persentase kelembaban udara |
| `uma/soil` | `Integer` | Setiap 5 detik (jika `> threshold`) | Data nilai analog sensor kelembaban tanah |
| `uma/pompa/status` | `String` | Setiap 5 detik (jika `> threshold`) | Status kondisi pompa (`ON` / `OFF`) |

### Subscribe (Broker ➔ ESP32)

| Topik | Payload | Aksi |
| :--- | :---: | :--- |
| `uma/pompa` | `"on"` | Mengaktifkan Relay (`LOW`) / Menyalakan pompa |
| `uma/pompa` | *(selain `"on"`)* | Mematikan Relay (`HIGH`) / Mematikan pompa |

---

## 🚀 Cara Instalasi & Penggunaan

1. **Clone atau Unduh Repositori**
   ```bash
   git clone https://github.com
   ```
2. **Buka File di Arduino IDE**
   Buka file `.ino` menggunakan Arduino IDE.
3. **Konfigurasi Kredensial**
   Sesuaikan kredensial Wi-Fi dan MQTT pada bagian awal kode sebelum mengunggahnya ke board:
   ```cpp
   const char ssid[] = "NAMA_WIFI_ANDA";
   const char pass[] = "PASSWORD_WIFI_ANDA";

   // Pada fungsi connect():
   client.connect("ESP32-Kebun", "USERNAME_MQTT", "PASSWORD_MQTT");
   ```
   ### Skema Rangkaian (Wiring Diagram)

```text
                       +-----------------------+

                       |         ESP32         |
                       |                       |
[LED RGB]              |                       |           [Sensor DHT22]
  ├── R ──[220Ω]───────┤ GPIO 27       GPIO 17 ├─────────── DATA
  ├── G ──[220Ω]───────┤ GPIO 26           3V3 ├─────────── VCC (+)
  ├── B ──[220Ω]───────┤ GPIO 25           GND ├─────────── GND (-)
  └── GND (-) ─────────┤ GND                   |

                       |                       |      [Soil Moisture Sensor]
[Modul Relay 1-Ch]     |               GPIO 34 ├─────────── AOUT (Signal)
  ├── IN (Signal) ─────┤ GPIO 16           3V3 ├─────────── VCC (+)
  ├── VCC (+) ─────────┤ VIN (5V)          GND ├─────────── GND (-)
  └── GND (-) ─────────┤ GND                   |
                       +-----------------------+

[Koneksi Pompa Air ke Relay]
  Adaptor 12V/5V (+) ──────► COM (Relay)
  NO (Relay) ──────────────► Pompa Air (+)
  Pompa Air (-) ───────────► Adaptor 12V/5V (-)
```
4. **Pilih Board & Port**
   * Pilih **Tools > Board > ESP32 Arduino > DOIT ESP32 DEVKIT V1** (sesuaikan dengan tipe board ESP32 milikmu).
   * Pilih **Port** COM yang sesuai.
5. **Upload Program**
   Klik tombol **Upload** dan pantau indikator LED RGB hingga menyala **Biru**.

---

## 📄 Lisensi

Proyek ini bersifat *open-source* dan bebas dikembangkan lebih lanjut di bawah lisensi [MIT License](LICENSE).
