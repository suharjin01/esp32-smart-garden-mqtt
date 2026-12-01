#include <WiFi.h>
#include <MQTT.h>
#include <NusabotSimpleTimer.h>
#include "DHTesp.h"

// Object
WiFiClient net;
MQTTClient client;
NusabotSimpleTimer timer;
DHTesp dhtSensor;

// Ganti dengan kredensial Wi-Fi Anda sebelum upload
const char ssid[] = "NAMA_WIFI_ANDA";
const char pass[] = "PASSWORD_WIFI_ANDA";

// Koneksi PIN GPIO
// PIN LED RGB
const int pinMerah = 27;
const int pinHijau = 26;
const int pinBiru = 25;

const int pinRelay = 16;
const int pinDHT = 17;
const int pinSoil = 34;      // Dipindah ke GPIO 34 (ADC1) agar aman saat Wi-Fi aktif
const int threshold = 2500;  // Ambang batas kelembaban untuk nyala matinya pompa

int temperature, humidity;
int oldTemperature, oldHumidity = 0;

void setup() {
  pinMode(pinMerah, OUTPUT);
  pinMode(pinHijau, OUTPUT);
  pinMode(pinBiru, OUTPUT);
  pinMode(pinRelay, OUTPUT);

  dhtSensor.setup(pinDHT, DHTesp::DHT22);

  WiFi.begin(ssid, pass);
  client.begin("kebunpintar.cloud.shiftr.io", net);

  client.onMessage(subscribeRelay);

  timer.setInterval(5000, publishDht);   // Publish data dari DHT22 setiap 5 detik
  timer.setInterval(5000, publishSoil);  // Publish data dari sensor Capacitive Soil setiap 5 detik

  connect();
}

void loop() {
  client.loop();
  timer.run();

  // Fitur auto-reconnect
  if (!client.connected()) {
    connect();
  }
}

void connect() {
  rgb(1, 0, 0);  // Merah menyala
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  rgb(0, 1, 0);  // Hijau menyala

  // Ganti kredensial broker MQTT sesuai akun Shiftr.io Anda
  while (!client.connect("ESP32-Kebun", "USERNAME_MQTT", "PASSWORD_MQTT")) {
    delay(500);
  }
  rgb(0, 0, 1);  // Biru menyala

  // Subscribe
  client.subscribe("uma/#", 1);
}

void publishDht() {
  TempAndHumidity data = dhtSensor.getTempAndHumidity();
  temperature = int(data.temperature);
  humidity = int(data.humidity);

  if (temperature != oldTemperature && humidity != oldHumidity) {
    client.publish("uma/dhtSuhu", String(data.temperature), false, 1);
    client.publish("uma/dhtKelembaban", String(data.humidity), false, 1);

    oldTemperature = temperature;
    oldHumidity = humidity;
  }
}

//void publishSoil() {
//  int value = analogRead(pinSoil);
//  String kelembaban = String(value);  // Diperbaiki: mengambil hasil pembacaan sensor (value)
//  String statusPompa = pinRelay ? "ON" : "OFF";
//
//  if (value > threshold) {
//    client.publish("uma/soil", kelembaban.c_str());
//    client.publish("uma/pompa/status", statusPompa.c_str());
//  }
//}

void publishSoil() {
  int value = analogRead(pinSoil);
  String kelembaban = String(value);
  // 1. Selalu kirim data sensor ke dashboard (baik basah maupun kering) 
  client.publish("uma/soil", kelembaban.c_str());
  // 2. Logika otomatis menyalakan/mematikan pompa 
  if (value > threshold) {
    // Tanah kering (> 2500) -> Nyalakan pompa (Active LOW)   
    digitalWrite(pinRelay, LOW);
  } else {
    // Tanah basah (<= 2500) -> Matikan pompa   
    digitalWrite(pinRelay, HIGH);
  }
  // 3. Baca status relay yang sebenarnya (LOW berarti ON) 
  String statusPompa = (digitalRead(pinRelay) == LOW) ? "ON" : "OFF";
  client.publish("uma/pompa/status", statusPompa.c_str());
}

void subscribeRelay(String &topic, String &data) {
  if (topic == "uma/pompa") {
    if (data == "on") {
      digitalWrite(pinRelay, LOW);
    } else {
      digitalWrite(pinRelay, HIGH);
    }
  }
}

void rgb(bool red, bool green, bool blue) {
  digitalWrite(pinMerah, red);
  digitalWrite(pinHijau, green);
  digitalWrite(pinBiru, blue);
}
