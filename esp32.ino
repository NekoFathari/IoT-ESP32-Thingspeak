#include <WiFi.h>
#include "ThingSpeak.h"
#include "DHT.h"

// --- KONFIGURASI WIFI & THINGSPEAK ---
const char* ssid = "Bondenkss_LTE";         // Ganti dengan nama WiFi kamu
const char* password = "Besokujian123!"; // Ganti dengan password WiFi kamu
unsigned long myChannelNumber = 3095489;      // Ganti dengan ID Channel ThingSpeak kamu
const char * myWriteAPIKey = "BDBQ6KGXYEUT6ZM4"; // Ganti dengan Write API Key ThingSpeak kamu

// --- INISIALISASI LIBRARY ---
WiFiClient client;
DHT dht(21, DHT11); // Inisialisasi sensor DHT11 pada pin GPIO 15

// --- KONFIGURASI PIN PERANGKAT ---
const int pinTrigger = 3;  // Pin Trigger sensor ultrasonik ke GPIO 5
const int pinEcho = 1;    // Pin Echo sensor ultrasonik ke GPIO 18
const int pinLed = 19;      // Pin LED ke GPIO 2
const int pinBuzzer = 5;   // Pin Buzzer ke GPIO 4

// --- VARIABEL GLOBAL ---
long durasi;
float jarakCm, jarakInch;

// --- FUNGSI SETUP (dijalankan sekali saat ESP32 pertama kali nyala) ---
void setup() {
  Serial.begin(115200); // Memulai komunikasi serial untuk debugging
  delay(10);

  // Mengatur mode pin
  pinMode(pinTrigger, OUTPUT);
  pinMode(pinEcho, INPUT);
  pinMode(pinLed, OUTPUT);
  pinMode(pinBuzzer, OUTPUT);
  
  dht.begin(); // Memulai sensor DHT

  // --- KONEKSI KE WIFI ---
  Serial.println();
  Serial.print("Menghubungkan ke ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi terhubung!");
  Serial.print("Alamat IP: ");
  Serial.println(WiFi.localIP());

  // Inisialisasi ThingSpeak
  ThingSpeak.begin(client);
}

// --- FUNGSI LOOP (dijalankan berulang-ulang) ---
void loop() {
  // --- 1. MEMBACA SENSOR ULTRASONIK ---
  digitalWrite(pinTrigger, LOW);
  delayMicroseconds(2);
  digitalWrite(pinTrigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrigger, LOW);

  durasi = pulseIn(pinEcho, HIGH);
  jarakCm = durasi * 0.034 / 2; // Konversi durasi ke sentimeter
  jarakInch = jarakCm / 2.54;   // Konversi cm ke inch

  Serial.print("Jarak: ");
  Serial.print(jarakCm);
  Serial.println(" cm");

  // --- 2. KONTROL LED & BUZZER BERDASARKAN JARAK ---
  // Kita gunakan jarak dalam cm untuk kontrol yang lebih presisi
  if (jarakCm < 1000 && jarakCm > 100) { // Jarak antara 1 s.d. 10 meter (100-1000 cm)
    // LED & Buzzer berkedip, semakin dekat semakin cepat
    int delayKedip = jarakCm / 10; // Menghitung delay berdasarkan jarak cm
    
    digitalWrite(pinLed, HIGH);
    digitalWrite(pinBuzzer, HIGH);
    delay(delayKedip);
    digitalWrite(pinLed, LOW);
    digitalWrite(pinBuzzer, LOW);
    delay(delayKedip);

  } else if (jarakCm <= 100) { // Jarak 1 meter atau kurang (<= 100 cm)
    // LED & Buzzer menyala terus menerus
    digitalWrite(pinLed, HIGH);
    digitalWrite(pinBuzzer, HIGH);

  } else { // Jarak lebih dari 10 meter (> 1000 cm)
    // Pastikan LED & Buzzer mati jika jarak jauh
    digitalWrite(pinLed, LOW);
    digitalWrite(pinBuzzer, LOW);
  }

  // --- 3. MEMBACA SENSOR SUHU & KELEMBABAN (DHT11) ---
  float kelembaban = dht.readHumidity();
  float suhu = dht.readTemperature();

  if (isnan(kelembaban) || isnan(suhu)) {
    Serial.println("Gagal membaca dari sensor DHT!");
  } else {
    Serial.print("Kelembaban: ");
    Serial.print(kelembaban);
    Serial.print(" %\t");
    Serial.print("Suhu: ");
    Serial.print(suhu);
    Serial.println(" *C");
  }

  // --- 4. MENGIRIM DATA KE THINGSPEAK ---
  // Atur field yang akan dikirim
  ThingSpeak.setField(1, suhu);
  ThingSpeak.setField(2, kelembaban);
  ThingSpeak.setField(3, jarakCm);    // ***PERUBAHAN: Mengirim data jarak dalam CM
  ThingSpeak.setField(4, jarakInch);

  int httpCode = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);

  if (httpCode == 200) {
    Serial.println("Channel ThingSpeak berhasil diupdate.");
  } else {
    Serial.println("Gagal mengupdate channel. HTTP error code " + String(httpCode));
  }
  
  // Beri jeda 15 detik sesuai aturan ThingSpeak
  delay(15000); 
}
