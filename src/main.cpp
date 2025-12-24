#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>

// ===== WIFI =====
const char *ssid = "Wokwi-GUEST";
const char *password = "";
WiFiClient wifiClient;

// ===== MQTT =====
const char *mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;
const char *topic_pub = "ITKPS/Labmqtt/IT";
PubSubClient mqttClient(wifiClient);

// ===== LED =====
#define RED_PIN 25
#define YELLOW_PIN 26
#define BLUE_PIN 32

// ===== DHT22 =====
#define DHTPIN 12
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// ===== LCD =====
LiquidCrystal_I2C lcd(0x27, 16, 2);

String publishMessage;

// ===== LCD Functions =====
void initLCD() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Starting...!");
  delay(1500);
}

void displayLCD(int col, int row, String msg, bool clear = true) {
  if (clear) lcd.clear();
  lcd.setCursor(col, row);
  lcd.print(msg);
}

// ===== WIFI =====
void setup_wifi() {
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
}

// ===== MQTT =====
void reconnectMQTT() {
  while (!mqttClient.connected()) {
    String clientId = "ESP32-" + String(random(0xffff), HEX);
    if (mqttClient.connect(clientId.c_str())) {
      // connected
    } else {
      delay(5000);
    }
  }
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);

  pinMode(RED_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);

  dht.begin();
  initLCD();
  setup_wifi();

  mqttClient.setServer(mqttServer, mqttPort);
}

// ===== LOOP =====
void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    displayLCD(0, 0, "Sensor Error");
    delay(2000);
    return;
  }

  displayLCD(0, 0, "Hum: " + String(humidity) + "%");
  displayLCD(0, 1, "Temp: " + String(temperature) + "C", false);

  // LED Logic
  digitalWrite(RED_PIN, temperature >= 35);
  digitalWrite(BLUE_PIN, temperature <= 15);
  digitalWrite(YELLOW_PIN, humidity < 30);

  publishMessage = "{\"temp\":" + String(temperature) +
                   ",\"hum\":" + String(humidity) + "}";

  mqttClient.publish(topic_pub, publishMessage.c_str());

  delay(2000);
}
