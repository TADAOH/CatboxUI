#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <ESP32Servo.h>
#include "config_secrets.h"
#include <WiFiUdp.h>
#include <NTPClient.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// ======================= FIREBASE SETUP =======================
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config; 

bool signupOK = false;
unsigned long sendDataPrevMillis = 0;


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
esp_now_peer_info_t peerInfo;

// --- Sensors & Pins ---
const int PIN_EC_SENSOR = 36;
const int PIN_TURBIDITY_SENSOR = 35; 
const int trigPin = 25;   
const int echoPin = 26;
#define SERVO_PIN 33

// --- Constants ---
const int NUM_READINGS = 10;
const float REFERENCE_VOLTAGE = 3.3; 
const int ADC_RESOLUTION = 4095;

// --- Variables ---
long duration; 
float distanceCm;
float waterTurbidity = 0.0;


// --- Servo ---
Servo waterServo;
const int SERVO_OPEN_POS = 130;
const int SERVO_CLOSED_POS = 0;
const int speedDelay = 100;
int servoPos = 0;

bool catDetected = false;
// เพิ่มไว้แถวๆ Global Variables ด้านบนสุด
int lastScheduledFeedMinute = -1; // ตัวแปรกันการจ่ายซ้ำ

// ======================= HELPER FUNCTIONS =======================
int getAveragedAnalogValue(int pin) {
    long sum = 0;
    for (int i = 0; i < NUM_READINGS; i++) {
        sum += analogRead(pin);
        delay(10);
    }
    return sum / NUM_READINGS;
}

void send_data_to_firebase() {
  if (Firebase.ready() && (millis() - sendDataPrevMillis > 5000 || sendDataPrevMillis == 0)) {
    sendDataPrevMillis = millis();

    // ส่งข้อมูลไปยัง Firebase
    Firebase.RTDB.setFloat(&fbdo, "/SmartCatBox_01/CurrentState/temp_ds18b20", incomingReadings.tempDS18);
    Firebase.RTDB.setFloat(&fbdo, "/SmartCatBox_01/CurrentState/temp_dht22", incomingReadings.tempDHT);
    Firebase.RTDB.setFloat(&fbdo, "/SmartCatBox_01/CurrentState/humid_dht22", incomingReadings.humidDHT);
    Firebase.RTDB.setFloat(&fbdo, "/SmartCatBox_01/CurrentState/ammonia_ppm", incomingReadings.ammoniaPPM);
    Firebase.RTDB.setFloat(&fbdo, "/SmartCatBox_01/CurrentState/weight", incomingReadings.weight);
    // turbidity
    Firebase.RTDB.setFloat(&fbdo, "/SmartCatBox_01/CurrentState/turbidity", waterTurbidity);
    Firebase.RTDB.setBool(&fbdo, "/SmartCatBox_01/CurrentState/cat_detected", catDetected);
    Firebase.RTDB.setString(&fbdo, "/SmartCatBox_01/CurrentState/update_time", timeClient.getFormattedTime());


    FirebaseJson json; // สร้าง JSON Object
    // ใส่ข้อมูลลงใน JSON
    json.set("temp_ds18", incomingReadings.tempDS18);
    json.set("temp_dht", incomingReadings.tempDHT);
    json.set("humid_dht", incomingReadings.humidDHT);
    json.set("ammonia", incomingReadings.ammoniaPPM);
    json.set("weight", incomingReadings.weight);
    // json.set("turbidity", waterTurbidity); 
    json.set("cat_detected", catDetected);
    // สำคัญ: เก็บเวลาไปด้วย (แนะนำ Epoch Time เป็นตัวเลข เพื่อเอาไปพลอตกราฟง่าย)
    json.set("timestamp", timeClient.getEpochTime()); 
    json.set("readable_time", timeClient.getFormattedTime());

    // ส่งข้อมูลแบบ PUSH (สร้าง Key ใหม่ต่อท้ายไปเรื่อยๆ)
    // ข้อมูลจะไปอยู่ที่ /SmartCatBox_01/History/-Nj... (รหัสยาวๆ)
    if (Firebase.RTDB.pushJSON(&fbdo, "/SmartCatBox_01/History", &json)) {
        Serial.println("History record saved!");
    } else {
        Serial.print("Failed to save history: ");
        Serial.println(fbdo.errorReason());
    }
    Serial.println("Current State updated.");
  } else {
    Serial.println("Firebase not ready or waiting for next interval.");
  }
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

void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("Last Packet Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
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

  // Serial.println("current pos = " + String(servoPos));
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

  // Serial.println("current pos = " + String(servoPos));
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
      controlWaterValve(true); 
      // ============ เพิ่มส่วนนี้เข้าไป ============
      // ส่งสัญญาณไปบอก ESP32-CAM ให้ทำงาน (ผ่าน Firebase)
      if (Firebase.ready()) {
        Serial.println("Triggering Camera...");
        // เขียนค่า true ไปที่ path /trigger_cam
        Firebase.RTDB.setBool(&fbdo, "/trigger_cam", true); 
      }
      // =========================================
  } else if (distanceCm >= 30.0 && catDetected) { // ถ้าแมวหายไป
      Serial.println("Cat has left the area.");
      catDetected = false;
      controlWaterValve(false); 
  }
}

// ======================= LOCAL SENSOR FUNCTIONS =======================
void readWaterQuality() {
    // Serial.println("\n--- DEBUG WATER QUALITY ---");
    
    // --- 1. Debug Turbidity (ความขุ่น) ---
    int turbRaw = getAveragedAnalogValue(PIN_TURBIDITY_SENSOR);
    float turbVoltage = turbRaw * (REFERENCE_VOLTAGE / ADC_RESOLUTION); // แปลงเป็น Voltage
    
    // --- ปรับสูตรใหม่: แปลงเป็น % ความขุ่น (0-100%) ---
    // ค่าอ้างอิงจากที่คุณวัดได้ (น้ำใส = 1.38V)
    float voltageClear = 1.38; // ค่าแรงดันตอนน้ำใสสุดๆ (Calibrate point)
    float voltageDirty = 0.00; // ค่าแรงดันตอนน้ำขุ่นสุดๆ (สมมติว่าเป็น 0V)

    float turbidityPercent = 0.0;

    // Logic: ยิ่งโวลต์น้อย = ยิ่งขุ่น, ยิ่งโวลต์มาก = ยิ่งใส
    if (turbVoltage >= voltageClear) {
        turbidityPercent = 0.0; // ใส 100% (ความขุ่นเป็น 0)
    } else {
        // เทียบบัญญัติไตรยางศ์ (Map float)
        // สูตร: แปลงช่วง [0.00 - 1.38] ไปเป็น [100 - 0]
        turbidityPercent = (voltageClear - turbVoltage) / (voltageClear - voltageDirty) * 100.0;
    }

    // ตัดค่าไม่ให้เกิน 100% หรือต่ำกว่า 0%
    if (turbidityPercent > 100.0) turbidityPercent = 100.0;
    if (turbidityPercent < 0.0) turbidityPercent = 0.0;

    // สร้างข้อความสถานะใหม่
    String status = "Normal";
    if (turbidityPercent < 10) {
        status = "Clear (Clean)";
    } else if (turbidityPercent < 50) {
        status = "Cloudy (Warning)";
    } else {
        status = "Very Dirty (Critical)";
    }

    // Serial.print("[Turbidity Pin "); Serial.print(PIN_TURBIDITY_SENSOR); Serial.println("]");
    // Serial.print("  Raw ADC:        "); Serial.println(turbRaw);
    // Serial.print("  Voltage (V):    "); Serial.println(turbVoltage);
    // Serial.print("  Turbidity (%):  "); Serial.print(turbidityPercent); Serial.println(" %");
    // Serial.print("  Status:         "); Serial.println(status);

    // --- 2. Debug EC ---
    int ecRaw = getAveragedAnalogValue(PIN_EC_SENSOR);
    float ecVoltage = ecRaw * (REFERENCE_VOLTAGE / ADC_RESOLUTION);
    
    // Serial.print("[EC Pin "); Serial.print(PIN_EC_SENSOR); Serial.println("]");
    // Serial.print("  Raw ADC:        "); Serial.println(ecRaw);
    // Serial.print("  Voltage (V):    "); Serial.println(ecVoltage);
    
    Serial.println("---------------------------");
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
  timeClient.update(); 
  timeData.hour = timeClient.getHours();
  timeData.minute = timeClient.getMinutes();
  
  timeData.command = 0; // Default คือไม่จ่าย

  if (Firebase.ready()) {
    
    // ==================================================
    // ส่วนที่ 1: ตรวจสอบปุ่มกดทันที (Manual Feed) - โค้ดเดิม
    // ==================================================
    if (Firebase.RTDB.getInt(&fbdo, "/SmartCatBox_01/Control/feed_now")) {
      if (fbdo.dataType() == "int" && fbdo.intData() == 1) {
           Serial.println("!!! COMMAND RECEIVED: FEED NOW !!!");
           timeData.command = 1;
           Firebase.RTDB.setInt(&fbdo, "/SmartCatBox_01/Control/feed_now", 0);
      }
    }

    // ==================================================
    // ส่วนที่ 2: ตรวจสอบเวลาตั้งล่วงหน้า (Schedule) - เพิ่มใหม่
    // ==================================================
    int targetHour = -1;
    int targetMinute = -1;

    // อ่านค่าชั่วโมงที่ตั้งไว้
    if (Firebase.RTDB.getInt(&fbdo, "/SmartCatBox_01/Control/schedule_hour")) {
        if (fbdo.dataType() == "int") targetHour = fbdo.intData();
    }
    // อ่านค่านาทีที่ตั้งไว้
    if (Firebase.RTDB.getInt(&fbdo, "/SmartCatBox_01/Control/schedule_minute")) {
        if (fbdo.dataType() == "int") targetMinute = fbdo.intData();
    }

    // ตรวจสอบว่าเวลาปัจจุบัน ตรงกับที่ตั้งไว้หรือไม่
    if (timeData.hour == targetHour && timeData.minute == targetMinute) {
        
        // *** สำคัญ: เช็คว่านาทีนี้เคยสั่งจ่ายไปหรือยัง ***
        if (timeData.minute != lastScheduledFeedMinute) {
             Serial.println("!!! SCHEDULE MATCHED: FEEDING !!!");
             
             timeData.command = 1; 
             
             // จำไว้ว่านาทีนี้จ่ายแล้ว (เพื่อไม่ให้เข้าเงื่อนไขนี้อีกจนกว่านาทีจะเปลี่ยน)
             lastScheduledFeedMinute = timeData.minute; 
        }
    } 
  }

  // ส่งข้อมูลไป Board 2
  esp_now_send(MAC_ESP_BACK, (uint8_t *) &timeData, sizeof(timeData));
}

void displayTime() {
  Serial.print("Current Time: ");
  Serial.print(timeData.hour);
  Serial.print(":");
  if (timeData.minute < 10) Serial.print("0");
  Serial.println(timeData.minute);
}
// ======================= SETUP =======================

void setup_wifi () {
  WiFi.mode(WIFI_AP_STA);
  Serial.print("Connecting to WiFi SSID: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int max_attempts = 30; // เพิ่มจำนวนครั้ง
  int attempt = 0;
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    attempt++;
    
    // ถ้าลองเกิน 30 ครั้ง (15 วินาที) ให้รีสตาร์ทบอร์ดใหม่เลย
    if (attempt > max_attempts) {
      Serial.println("\nWiFi Failed! Restarting...");
      ESP.restart();
    }
  }
  
  Serial.println("\nWiFi connected.");
  Serial.print("Channel: ");
  Serial.println(WiFi.channel()); // ดูว่าเกาะอยู่ที่ Channel ไหน
  timeClient.begin();
}

void setup_espnow() {
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_register_send_cb(OnDataSent);
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));

  // คัดลอก MAC Address
  memcpy(peerInfo.peer_addr, MAC_ESP_BACK, 6);
  
  // *** แก้จุดนี้ ***
  // ให้ใช้ Channel เดียวกับที่ WiFi เชื่อมต่ออยู่
  peerInfo.channel = WiFi.channel();  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
  } else {
    Serial.println("Peer added (Channel: ");  Serial.print(peerInfo.channel); Serial.println(")");
  }
}

void setup_firebase() {
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  // Debug: print config to verify values seen by the library
  Serial.print("Firebase API Key: ");
  Serial.println(config.api_key.c_str());
  Serial.print("Firebase DB URL: ");
  Serial.println(config.database_url.c_str());
  delay(200);
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase Sign up OK");
    signupOK = true;
  } else {
    Serial.printf("%s\n", config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  // Seed the random generator (ESP32 specific)
  randomSeed(esp_random());  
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
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); // กันไฟตกจาก wifi
  Serial.begin(115200);
  Serial.println("\n--- Board 1 (Receiver/Gateway) ---");

  setup_wifi();
  setup_espnow();
  setup_firebase();
  setup_ultrasonic();
  setup_water_quality();
  analogReadResolution(12);
  setup_servo();
}

void loop() {
  Serial.println("\n[Board 1 Status]");
  displayTime();
  // 1. อ่านค่า Sensor ของตัวเอง
  readWaterQuality();
  readUltrasonic();
  checkAndControlWater();
  get_and_send_time();
  send_data_to_firebase();
  // 2. ข้อมูลจาก Board 2 จะถูกปริ้นท์อัตโนมัติผ่านฟังก์ชัน OnDataRecv เมื่อส่งมาถึง
  delay(2000); // อ่านค่าทุก 2 วินาที
}
