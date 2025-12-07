#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <ESP32Servo.h>
#include "config_secrets.h"
#include <WiFiUdp.h>
#include <NTPClient.h>

// ======================= NTP TIME SETUP =======================
WiFiUDP ntpUDP;
// ตั้งค่า Offset เวลา: 25200 วินาที = 7 ชั่วโมง (UTC+7 Thailand)
NTPClient timeClient(ntpUDP, "pool.ntp.org", 25200, 60000);

// ======================= CONFIG PART =======================
// Structure ข้อมูลที่จะรับจาก Board 2 (ต้องตรงกันเป๊ะทั้ง 2 บอร์ด)
typedef struct struct_message {
  float tempDS18;
  float tempDHT;
  float humidDHT;
  float ammoniaPPM;
  float weight;
} struct_message;

typedef struct struct_time {
  int hour;
  int minute;
  int command;
} struct_time;

struct_time timeData;
struct_message incomingReadings;

// --- Sensors & Pins ---
const int PIN_EC_SENSOR = 34;
const int PIN_TURBIDITY_SENSOR = 35; 
const int trigPin = 25;   
const int echoPin = 26;

// --- Constants ---
const int NUM_READINGS = 10;
const float REFERENCE_VOLTAGE = 3.3; 
const int ADC_RESOLUTION = 4095;

// --- Variables ---
long duration; 
float distanceCm;

// --- Servo ---
#define SERVO_PIN 33
Servo waterServo;
const int SERVO_OPEN_POS = 150;
const int SERVO_CLOSED_POS = 0;
const int speedDelay = 4;
int servoPos = 0;

bool catDetected = false;

// ======================= HELPER FUNCTIONS =======================
int getAveragedAnalogValue(int pin) {
    long sum = 0;
    for (int i = 0; i < NUM_READINGS; i++) {
        sum += analogRead(pin);
        delay(10);
    }
    return sum / NUM_READINGS;
}


// ======================= CALLBACK FUNCTION =======================
// ฟังก์ชันนี้จะทำงานเมื่อได้รับข้อมูลจาก Board 2
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
  memcpy(&incomingReadings, incomingData, sizeof(incomingReadings));
  Serial.println("\n--- Data Received from Board 2 ---");
  Serial.print("DS18B20 Temp: "); Serial.println(incomingReadings.tempDS18);
  Serial.print("DHT Temp: "); Serial.println(incomingReadings.tempDHT);
  Serial.print("DHT Humid: "); Serial.println(incomingReadings.humidDHT);
  Serial.print("Ammonia PPM: "); Serial.println(incomingReadings.ammoniaPPM);
  Serial.print("Weight: "); Serial.println(incomingReadings.weight);
  Serial.println("----------------------------------");
}

// === SERVO CONTROL FUNCTIONS ===
void fastMove(int targetPos) {
  if (targetPos == servoPos) return;

  // ถ้า speedDelay เป็น 0 คือสั่งตรงๆ (เสี่ยงหลุดสุด)
  if (speedDelay == 0) {
      waterServo.write(targetPos);
      servoPos = targetPos;
      return;
  }

  // ขยับแบบมีจังหวะนิดเดียวเพื่อให้ไฟตามทัน
  if (targetPos > SERVO_OPEN_POS) targetPos = SERVO_OPEN_POS;
  if (targetPos < SERVO_CLOSED_POS) targetPos = SERVO_CLOSED_POS;

  if (targetPos > servoPos) {
    for (int i = servoPos; i <= targetPos; i += 2) { // ขยับทีละ 2 องศาเพื่อความไว
      waterServo.write(i);
      delay(speedDelay); 
    }
  } else {
    for (int i = servoPos; i >= targetPos; i -= 2) {
      waterServo.write(i);
      delay(speedDelay); 
    }
  }
  waterServo.write(targetPos); // ย้ำตำแหน่งสุดท้าย
  servoPos = targetPos;

  Serial.println("current pos = " + String(servoPos));
}

void smoothMove(int targetPos) {
  if (targetPos == servoPos) return;

  if (targetPos > SERVO_OPEN_POS) targetPos = SERVO_OPEN_POS;
  if (targetPos < SERVO_CLOSED_POS) targetPos = SERVO_CLOSED_POS;

  int step = (targetPos > servoPos) ? 1 : -1;
  for (int i = servoPos; i != targetPos; i += step) {
    waterServo.write(i);
    delay(20); 
  }
  waterServo.write(targetPos); 
  servoPos = targetPos;

  Serial.println("current pos = " + String(servoPos));
}

void controlWaterValve(bool openValve) {
    if (openValve) {
        Serial.println("Opening Water Valve...");
        smoothMove(SERVO_OPEN_POS);
    } else {
        Serial.println("Closing Water Valve...");
        smoothMove(SERVO_CLOSED_POS);
    }
}

void checkAndControlWater() {
  if (distanceCm < 30.0 && !catDetected) { // ถ้าเจอแมวและยังไม่เคยเจอ
      Serial.println("Cat detected within 30 cm!");
      catDetected = true;
      controlWaterValve(true); // เปิดวาล์ว
  } else if (distanceCm >= 30.0 && catDetected) { // ถ้าแมวหายไป
      Serial.println("Cat has left the area.");
      catDetected = false;
      controlWaterValve(false); // ปิดวาล์ว
  }
}

// ======================= LOCAL SENSOR FUNCTIONS =======================
void readWaterQuality() {
    // --- Turbidity ---
    int turbRaw = getAveragedAnalogValue(PIN_TURBIDITY_SENSOR);
    float voltage = turbRaw * (REFERENCE_VOLTAGE / ADC_RESOLUTION);
    float turbidity = -1120.4 * pow(voltage, 2) + 5742.3 * voltage - 4352.9;

    if (voltage >= 3.20) turbidity = 0.00; 
    else if (voltage < 2.5) turbidity = 3000.0;
    if (turbidity < 0) turbidity = 0;

    Serial.print("[Turbid]  ");
    Serial.print("Val: "); Serial.print(turbidity); Serial.println(" NTU");

    // --- EC ---
    int ecRaw = getAveragedAnalogValue(PIN_EC_SENSOR);
    Serial.print("[EC]      ");
    Serial.print("Raw: "); Serial.println(ecRaw);
}

void readUltrasonic(){
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);
    duration = pulseIn(echoPin, HIGH);
    distanceCm = duration * 0.017;

    Serial.print("[Distance] ");
    Serial.print(distanceCm);
    Serial.println(" cm");
}

void get_and_send_time() {
  timeData.hour = timeClient.getHours();
  timeData.minute = timeClient.getMinutes();
  timeData.command = 0; // 0=ปกติ

   // ส่งเวลาไปหา Board 2 (MAC_ESP_BACK)
  esp_now_send(MAC_ESP_BACK, (uint8_t *) &timeData, sizeof(timeData));
}

// ======================= SETUP =======================
void setup_espnow() {
  // Init ESP-NOW
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Register Callback
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));
}

void setup_ultrasonic() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
}

void setup_water_quality() {
  pinMode(PIN_EC_SENSOR, INPUT);
  pinMode(PIN_TURBIDITY_SENSOR, INPUT);
}

void setup_servo() {
  waterServo.attach(SERVO_PIN);
}

// ======================= MAIN =======================
void setup() {
  Serial.begin(115200);
  Serial.println("\n--- Board 1 (Receiver/Gateway) ---");

  setup_espnow();
  setup_ultrasonic();
  setup_water_quality();
  analogReadResolution(12);

  // Servo
  waterServo.attach(SERVO_PIN);
}

void loop() {
  Serial.println("\n[Board 1 Status]");
  // 1. อ่านค่า Sensor ของตัวเอง
  readWaterQuality();
  readUltrasonic();
  checkAndControlWater();

  // 2. ข้อมูลจาก Board 2 จะถูกปริ้นท์อัตโนมัติผ่านฟังก์ชัน OnDataRecv เมื่อส่งมาถึง

  delay(2000); // อ่านค่าทุก 2 วินาที
}
