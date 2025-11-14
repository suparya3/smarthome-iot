#include <ESP8266WiFi.h>
#include <ArduinoJson.h>
#include <ESP8266HTTPClient.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>

// konfigurasi wifi
const char* ssid = "KEPADAMU 200MB DARI SEKARANG";
const char* password = "kudanil1";

#define DHTPIN D4
#define LEDYELLOW D6
#define LEDRED D1
#define LEDGREEN D2
#define LEDWHITE D3
#define LEDYELLOW2 D8
#define LEDRED2 D5
#define DHTTYPE DHT22


float thresholdTemp = 30.0; // nilai default
int pinLampu[6] = {D6, D1, D2, D3, D8, D5};

DHT_Unified dht(DHTPIN, DHTTYPE);
uint32_t delayMS;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // koneksi ke WiFi
  Serial.println();
  Serial.print("Menghubungkan ke WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Terkoneksi!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Inisialisasi DHT
  dht.begin();
  // pinMode(BUZZERPIN, OUTPUT);
  // digitalWrite(BUZZERPIN, LOW); ///tambahan kode baru
  pinMode(LEDGREEN, OUTPUT);
  digitalWrite(LEDGREEN, LOW);
  pinMode(LEDRED, OUTPUT);
  digitalWrite(LEDRED, LOW);
  pinMode(LEDYELLOW, OUTPUT);
  digitalWrite(LEDYELLOW, LOW);
  pinMode(LEDWHITE, OUTPUT);
  digitalWrite(LEDWHITE, LOW);
  pinMode(LEDYELLOW2, OUTPUT);
  digitalWrite(LEDYELLOW2, LOW);
  pinMode(LEDRED2, OUTPUT);
  digitalWrite(LEDRED2, LOW);

  sensor_t sensor;
  dht.temperature().getSensor(&sensor);
  dht.humidity().getSensor(&sensor);
  delayMS = sensor.min_delay / 1000;

  for (int i =  0; i <0;  i++) {
    pinMode(pinLampu[i], OUTPUT);
  }
}

void loop() {
  getThresholdFromServer();
  lampu();
  delay(delayMS);

  sensors_event_t event;

  // Baca suhu
  dht.temperature().getEvent(&event);
  float temperature = event.temperature;

  // Baca kelembapan
  dht.humidity().getEvent(&event);
  float humidity = event.relative_humidity;

  // Cek pembacaan
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Gagal baca sensor DHT!");
    return;
  }

  // Tampilkan hasil di Serial Monitor
  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  


  // menambah logika suhu
  if (temperature > thresholdTemp) {
    Serial.println("🔥 suhu diatas 31° buzzer menyala kink !");
    // digitalWrite(LEDRED, HIGH);
    // digitalWrite(BUZZERPIN, HIGH);    
    // digitalWrite(LEDGREEN, LOW);
  } else {
    Serial.println("suhu normal");
    // digitalWrite(BUZZERPIN, LOW);
    // digitalWrite(LEDGREEN, HIGH);
    // digitalWrite(LEDRED, LOW);
  }

  // Jika WiFi terkoneksi
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;

    String url = "http://10.117.169.173:8000/update-data/";
    url += String(temperature, 1) + "/" + String(humidity, 1);

    Serial.print("Mengirim data ke: ");
    Serial.println(url);

    http.begin(client, url);
    int httpCode = http.GET();

    if (httpCode > 0) {
      Serial.printf("HTTP Response code: %d\n", httpCode);
      String payload = http.getString();
      Serial.println("Response: ");
      Serial.println(payload);
    } else {
      Serial.printf("Gagal mengirim data. Error: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
  } else {
    Serial.println("WiFi tidak terkoneksi. Mencoba ulang...");
    WiFi.reconnect();
  }

  delay(1000);
}

void getThresholdFromServer() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;
    http.begin(client, "http://10.117.169.173:8000/get-setting/");
    int httpCode = http.GET();

    if (httpCode > 0) {
      String payload = http.getString();
      Serial.println("Data setting dari server:");
      Serial.println(payload);

      int pos = payload.indexOf("threshold_temp");
      if (pos != -1) {
        int colon = payload.indexOf(":", pos);
        int end = payload.indexOf("}", colon);
        String valueStr = payload.substring(colon + 1, end);
        thresholdTemp = valueStr.toFloat();
      }
    } else {
      Serial.printf("Gagal ambil setting: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
  }
}

void lampu() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;
    http.begin(client, "http://10.117.169.173:8000/get-lampu");
    int httpCode = http.GET();

    if (httpCode > 0) {
      String payload = http.getString();
      Serial.println("Data LAMPUU dari server:");
      Serial.println(payload);
      StaticJsonDocument<700> doc;
      DeserializationError error = deserializeJson(doc, payload);

      if (!error){
        for (int i = 0; i < doc.size(); i++) {
          int id = doc[i]["id"];
          String nama = doc[i]["nama"].as<String>();
          int status = doc[i]["status"];
          
          // ubah lampu 1->index 0
          int index = id - 1;

          int pinLampu[6] = {D6, D1, D2, D3, D8, D5};

          // kontrol LED 
          if (index >= 0 && index < 6) {
            digitalWrite(pinLampu[index], status);

            Serial.print("nama : ");
            Serial.print(nama);
            Serial.print(" = ");
            
            Serial.println(status);
          }
        }
      }
      
    } else {
      Serial.printf("Gagal ambil LAMPU: %s\n", http.errorToString(httpCode).c_str());
    }

    http.end();
  }
}


