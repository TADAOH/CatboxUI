#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "HX711.h"
#include <ESP32Servo.h>
#include "config_secrets.h" // config ต่างๆ เช่น MAC_ESP_FRONT

// ======================= DATA STRUCTURES =======================

// 1. ส่งออก: ข้อมูล Sensor (ส่งไป Board 1)
typedef struct struct_message {
  float tempDS18;
  float tempDHT;
  float humidDHT;
  float ammoniaPPM;
  float weight;
} struct_message;

struct_message myData; // ตัวแปรสำหรับส่ง

// 2. รับเข้า: ข้อมูลเวลา (รับมาจาก Board 1)
typedef struct struct_time {
  int hour;
  int minute;
  int command; // เผื่อไว้ส่งคำสั่ง manual feed (0=none, 1=feed)
} struct_time;

struct_time incomingTime; // ตัวแปรสำหรับรับ
esp_now_peer_info_t peerInfo;

// ======================= VARIABLES =======================

// Time & Feeding State
int currentHour = -1;
int currentMinute = -1;
int lastFedMinute = -1; // เพื่อป้องกันการให้อาหารซ้ำในนาทีเดิม

// ตั้งเวลาให้อาหารที่นี่ (เช่น 8:00 และ 17:00)
const int FEED_TIME_1_HOUR = 8;
const int FEED_TIME_1_MIN = 0;
const int FEED_TIME_2_HOUR = 17;
const int FEED_TIME_2_MIN = 0;

// Servo Settings
#define SERVO_PIN 33
Servo feedServo;
int servoPos = 0;
int speedDelay = 4; 
const int SERVO_CLOSE_POS = 0;   // องศาปิด
const int SERVO_OPEN_POS = 130;   // องศาเปิด (ปรับตามต้องการ)

// --- Sensors Definition ---
// 1. DHT
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// 2. DS18B20
const int PIN_ONE_WIRE = 15;
OneWire oneWire(PIN_ONE_WIRE);
DallasTemperature sensors(&oneWire);

// 3. MQ-137
#define PIN_MQ_ANALOG 32 
#define PIN_MQ_DIGITAL 5
#define RL_VALUE 10.0
#define R0_VALUE 21.85 
#define MQ_A 127.79
#define MQ_B -2.06
const float REFERENCE_VOLTAGE = 3.3; 
const int ADC_RESOLUTION = 4095;

// 4. Load Cell
const int PIN_LOADCELL_DOUT = 18;
const int PIN_LOADCELL_SCK = 22;
HX711 scale;
float calibration_factor = 1922.0; 

// ======================= SENSOR FUNCTIONS =======================

float getDS18B20() {
    sensors.requestTemperatures();
    float t = sensors.getTempCByIndex(0);
    if(t == DEVICE_DISCONNECTED_C) return -127.0;
    return t;
}

void getDHT(float &h, float &t) {
    h = dht.readHumidity();
    t = dht.readTemperature();
    if (isnan(h) || isnan(t)) { h = 0; t = 0; }
}

float getMQ137() {
    int analogValue = analogRead(PIN_MQ_ANALOG);
    float voltage = analogValue * (REFERENCE_VOLTAGE / ADC_RESOLUTION);
    float rs = 0;
    if (voltage != 0) {
        rs = ((5.0 * RL_VALUE) / voltage) - RL_VALUE;
    }
    float ratio = rs / R0_VALUE;
    float ppm = MQ_A * pow(ratio, MQ_B);
    return ppm;
}

float getWeight() {
    if (scale.is_ready()) {
        return scale.get_units(5);
    }
    return 0.0;
}

void display_sensor_values() {
    Serial.println("--- SENSORS ---");
    Serial.print("Temp DS18: "); Serial.print(myData.tempDS18); Serial.println(" C | ");
    Serial.print("Temp DHT: "); Serial.print(myData.tempDHT); Serial.println(" C | ");
    Serial.print("Humid DHT: "); Serial.print(myData.humidDHT); Serial.println(" % | ");
    Serial.print("Ammonia: "); Serial.print(myData.ammoniaPPM); Serial.println(" PPM | ");
    Serial.print("Weight: "); Serial.print(myData.weight); Serial.println(" g");
    Serial.println("---------------");
}

// ======================= SERVO & FEEDING =======================

void fastMove(int targetPos) {
  if (targetPos == servoPos) return;

  if (speedDelay == 0) {
      feedServo.write(targetPos);
      servoPos = targetPos;
      return;
  }

  if (targetPos > servoPos) {
    for (int i = servoPos; i <= targetPos; i += 2) { 
      feedServo.write(i);
      delay(speedDelay); 
    }
  } else {
    for (int i = servoPos; i >= targetPos; i -= 2) {
      feedServo.write(i);
      delay(speedDelay); 
    }
  }
  feedServo.write(targetPos);
  servoPos = targetPos;
  // Serial.println("Servo Pos: " + String(servoPos));
}

// ฟังก์ชันสั่งให้อาหาร
void performFeeding() {
    Serial.println("!!! FEEDING TIME !!!");
    fastMove(SERVO_OPEN_POS); // เปิด
    delay(1000);              // ค้างไว้ 1 วินาที (ปรับปริมาณอาหารตรงนี้)
    fastMove(SERVO_CLOSE_POS); // ปิด
    Serial.println("Feeding Done.");
}

// เช็คเวลาเพื่อให้อาหาร
void checkFeedingSchedule() {
    // ถ้ายังไม่ได้รับเวลาจาก Board 1 เลย ให้ข้ามไปก่อน
    if (currentHour == -1) return;

    // เช็คเงื่อนไขเวลา (รอบเช้า หรือ รอบเย็น)
    bool isTime1 = (currentHour == FEED_TIME_1_HOUR && currentMinute == FEED_TIME_1_MIN);
    bool isTime2 = (currentHour == FEED_TIME_2_HOUR && currentMinute == FEED_TIME_2_MIN);
    
    // เช็คว่ายังไม่เคยให้อาหารในนาทีนี้ (Prevent Multiple feeds in same minute)
    if ((isTime1 || isTime2) && (currentMinute != lastFedMinute)) {
        performFeeding();
        lastFedMinute = currentMinute; // จำไว้ว่านาทีนี้ให้ไปแล้ว
    }
    
    // รีเซ็ตค่า lastFedMinute เมื่อเวลาเปลี่ยน เพื่อเตรียมพร้อมรอบถัดไป
    if (!isTime1 && !isTime2) {
        lastFedMinute = -1;
    }
}

// ======================= ESP-NOW CALLBACKS =======================

// 1. ส่งข้อมูลเสร็จ (TX Callback)
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  // Serial.print("Last Packet Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

// 2. ได้รับข้อมูล (RX Callback) -> รับเวลาจาก Board 1
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
    // ต้องตรวจสอบว่าข้อมูลที่เข้ามาขนาดตรงกับ struct_time ไหม
    if (len == sizeof(struct_time)) {
        memcpy(&incomingTime, incomingData, sizeof(incomingTime));
        
        // อัปเดตเวลาปัจจุบันของบอร์ดนี้
        currentHour = incomingTime.hour;
        currentMinute = incomingTime.minute;
        
        Serial.print("[RX Time] "); 
        Serial.print(currentHour); Serial.print(":"); Serial.println(currentMinute);

        // ถ้า Board 1 ส่ง command=1 มา สั่งให้ Feed ทันที (Manual Feed)
        if (incomingTime.command == 1) {
             performFeeding();
        }
    }
}

// ======================= SETUP =======================
void setup_weight() {
  scale.begin(PIN_LOADCELL_DOUT, PIN_LOADCELL_SCK);
  scale.set_scale(calibration_factor);
  // scale.tare();
}

void setup_dht_ds18() {
  dht.begin();
  sensors.begin();
}

void setup_mq137() {
  pinMode(PIN_MQ_ANALOG, INPUT);
  pinMode(PIN_MQ_DIGITAL, INPUT);
}

void setup_servo() {
  feedServo.attach(SERVO_PIN);
  fastMove(SERVO_CLOSE_POS); // เริ่มต้นที่ตำแหน่งปิด
}

void setup_espnow() {
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Register Callbacks (สำคัญ: ต้องมีทั้งรับและส่ง)
  esp_now_register_send_cb(OnDataSent);
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv)); // <-- เพิ่มบรรทัดนี้เพื่อรับเวลา

  // Register Peer (Board 1)
  memcpy(peerInfo.peer_addr, MAC_ESP_FRONT, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }
}

// ======================= MAIN =======================
void setup() {
  Serial.begin(115200);
  Serial.println("\n--- Board 2 (Sender + Auto Feeder) ---");
  setup_weight();
  setup_dht_ds18();
  setup_mq137();
  setup_servo();
  setup_espnow();
}

void loop() {
  // 1. ตรวจสอบเวลาเพื่อให้อาหาร
  // ทำงานโดยอาศัยตัวแปร currentHour ที่ถูกอัปเดตจาก OnDataRecv
  checkFeedingSchedule();

  // 2. อ่านค่า Sensor
  float h, t_dht;
  getDHT(h, t_dht);
  
  myData.tempDS18 = getDS18B20();
  myData.tempDHT = t_dht;
  myData.humidDHT = h;
  myData.ammoniaPPM = getMQ137();
  myData.weight = getWeight();

  // 3. ส่งข้อมูลไป Board 1
  esp_err_t result = esp_now_send(MAC_ESP_FRONT, (uint8_t *) &myData, sizeof(myData));

  // Debug Print
  display_sensor_values();

  delay(2000); // อ่านค่าและส่งทุก 2 วินาที
}
