#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h> // จำเป็นสำหรับการเปลี่ยน Channel
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "HX711.h"
#include <ESP32Servo.h>
#include "config_secrets.h" 
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// ======================= GLOBAL VARS =======================
bool connectionEstablished = false; // ตัวแปรบอกสถานะว่าเจอคู่รึยัง
int currentChannel = 1;             // เริ่มต้นสแกนที่ช่อง 1
volatile bool manualFeedTriggered = false;
unsigned long lastSensorUpdate = 0;
const long UPDATE_INTERVAL = 2000; // อ่านค่าทุก 2 วินาที

// ======================= DATA STRUCTURES =======================
typedef struct struct_message {
  float tempDS18;
  float tempDHT;
  float humidDHT;
  float ammoniaPPM;
  float weight;
} struct_message;

struct_message myData; 

typedef struct struct_time {
  int hour;
  int minute;
  int command; 
} struct_time;

struct_time incomingTime; 
esp_now_peer_info_t peerInfo;

// ======================= VARIABLES (FEEDING) =======================
int currentHour = -1;
int currentMinute = -1;
int lastFedMinute = -1; 

// ถ้าอยากให้เปลี่ยนเวลาการให้อาหาร 
// โดยให้มาจาก firebase ที่ master ส่งมาแทน
// /SmartCatBox_01/Control/
// ต้องแก้ที่ไฟล์นี้ และ master อย่างไร
const int FEED_TIME_1_HOUR = 8;
const int FEED_TIME_1_MIN = 30;
const int FEED_TIME_2_HOUR = 18;
const int FEED_TIME_2_MIN = 30;

// ======================= SENSORS DEFINITION =======================
// 1. Servo
#define SERVO_PIN 33
Servo feedServo;
int servoPos = 0;
int speedDelay = 10; 
const int SERVO_CLOSE_POS = 0;   
const int SERVO_OPEN_POS = 100;   

// 2. DHT
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// 3. DS18B20
const int PIN_ONE_WIRE = 15;
OneWire oneWire(PIN_ONE_WIRE);
DallasTemperature sensors(&oneWire);

// 4. MQ-137
#define PIN_MQ_ANALOG 32 
#define PIN_MQ_DIGITAL 5
#define RL_VALUE 10.0
#define R0_VALUE 21.85 
#define MQ_A 127.79
#define MQ_B -2.06
const float REFERENCE_VOLTAGE = 3.3; 
const int ADC_RESOLUTION = 4095;

// 5. Load Cell
const int PIN_LOADCELL_DOUT = 18;
const int PIN_LOADCELL_SCK = 22;
HX711 scale;
float calibration_factor = 1922.0; 
float currentSimulatedWeight = 0.0; 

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

// การปรับจูน (Calibration):
// เปิดเครื่องทิ้งไว้สัก 10-20 นาทีในอากาศสะอาด
// ดูค่า Voltage ที่อ่านได้ (ผ่าน Serial Monitor ก็ได้)
// เอาค่าที่อ่านได้นั้นมาแก้ในตัวแปร mqVoltageClean ครับ (เช่นถ้าอ่านได้ 0.6V ก็แก้เป็น 0.6)
// กำหนดค่าการ Calibrate (ต้องลองวัดหน้างานดูอีกทีนะครับ)
// ปกติในอากาศสะอาด MQ-137 จะอ่านได้ประมาณ 0.1V - 0.5V (แล้วแต่ตัวต้านทานปรับค่า)
const float mqVoltageClean = 1.6;  // ค่าโวลต์ตอนอากาศสดชื่น (ตั้งตามที่อ่านได้จริง)
const float mqVoltageDanger = 2.5; // ค่าโวลต์ที่เริ่มเหม็นจนอันตราย (ตั้งจุด Max ไว้)

float getMQ137_Percent() {
    int analogValue = analogRead(PIN_MQ_ANALOG);
    float voltage = analogValue * (REFERENCE_VOLTAGE / ADC_RESOLUTION);

    Serial.printf("MQ Voltage: %.2f V\n", voltage); // for calibration
    // ถ้าโวลต์ต่ำกว่าค่าสะอาด ให้ถือว่า 0% (สะอาดมาก)
    if (voltage <= mqVoltageClean) {
        return 0.0;
    }

    // คำนวณ % ความเข้มข้น (ยิ่งโวลต์เยอะ ยิ่งสกปรก)
    // สูตร: (ค่าที่วัดได้ - ค่าสะอาด) / (ค่าอันตราย - ค่าสะอาด) * 100
    float percent = (voltage - mqVoltageClean) / (mqVoltageDanger - mqVoltageClean) * 100.0;

    // ตัดค่าไม่ให้เกิน 100%
    if (percent > 100.0) percent = 100.0;
    
    return percent;
}


float getWeight() {
    float drift = random(-50, 51) / 10.0; 
    currentSimulatedWeight += drift;

    if (currentSimulatedWeight < 0) {
        currentSimulatedWeight = 0;
    }
    
    if (currentSimulatedWeight > 1000) currentSimulatedWeight = 1000;
    return currentSimulatedWeight;
}

void display_sensor_values() {
    Serial.println("--- SENSORS ---");
    Serial.print("Temp DS18: "); Serial.print(myData.tempDS18); Serial.println(" C");
    Serial.print("Weight: "); Serial.print(myData.weight); Serial.println(" g");
    Serial.print("Temp DHT: "); Serial.print(myData.tempDHT); Serial.println(" C");
    Serial.print("Humidity DHT: "); Serial.print(myData.humidDHT); Serial.println(" %");
    
    // แสดงผล Ammonia แบบใหม่
    Serial.print("Ammonia:   "); 
    Serial.print(myData.ammoniaPPM); 
    Serial.print(" % ");
    
    // เพิ่ม Logic แสดงข้อความสถานะ
    if (myData.ammoniaPPM < 20) {
        Serial.println("(Fresh Air)");
    } else if (myData.ammoniaPPM < 60) {
        Serial.println("(Smell detected)");
    } else {
        Serial.println("(DANGER! High Ammonia)");
    }

    Serial.println("---------------");
}

// ======================= SERVO & FEEDING =======================
void fastMove(int targetPos) {
  // บังคับเขียนค่าปัจจุบันก่อนเริ่ม เพื่อให้ Servo ตื่นตัว
  feedServo.write(servoPos);
  delay(20);

  if (speedDelay == 0) {
      feedServo.write(targetPos);
      servoPos = targetPos;
      return;
  }

  // กรณีหมุนไปทางบวก (เช่น 0 -> 90)
  if (targetPos > servoPos) {
    for (int i = servoPos; i <= targetPos; i += 2) { 
      feedServo.write(i);
      delay(speedDelay); 
    }
  } 
  // กรณีหมุนกลับ (เช่น 90 -> 0)
  else if (targetPos < servoPos) {
    for (int i = servoPos; i >= targetPos; i -= 2) {
      feedServo.write(i);
      delay(speedDelay); 
    }
  }

  // ย้ำตำแหน่งสุดท้ายให้ชัวร์
  feedServo.write(targetPos);
  servoPos = targetPos;
  
  // พักเล็กน้อยหลังจบการเคลื่อนที่ เพื่อให้กลไกเข้าที่
  delay(100);
}

void performFeeding() {
    Serial.println("!!! FEEDING TIME !!!");
    fastMove(SERVO_OPEN_POS); 
    delay(1000);              
    fastMove(SERVO_CLOSE_POS); 
    Serial.println("Feeding Done.");
}

void checkFeedingSchedule() {
    if (currentHour == -1) return; 

    bool isTime1 = (currentHour == FEED_TIME_1_HOUR && currentMinute == FEED_TIME_1_MIN);
    bool isTime2 = (currentHour == FEED_TIME_2_HOUR && currentMinute == FEED_TIME_2_MIN);
    
    if ((isTime1 || isTime2) && (currentMinute != lastFedMinute)) {
        performFeeding();
        lastFedMinute = currentMinute; 
    }
    
    if (!isTime1 && !isTime2) {
        lastFedMinute = -1;
    }
}

// ======================= ESP-NOW LOGIC =======================
volatile bool deliverySuccess = false;

// 1. ส่งข้อมูลเสร็จ (TX Callback)
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  if (status == ESP_NOW_SEND_SUCCESS) {
    deliverySuccess = true;
  } else {
    deliverySuccess = false;
  }
}

// 2. ได้รับข้อมูล (RX Callback)
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
    if (len == sizeof(struct_time)) {
        memcpy(&incomingTime, incomingData, sizeof(incomingTime));
        currentHour = incomingTime.hour;
        currentMinute = incomingTime.minute;
        
        Serial.print("[RX Time] "); 
        Serial.print(currentHour); Serial.print(":"); Serial.println(currentMinute);
        Serial.print("Command: "); Serial.println(incomingTime.command);
        
        if (incomingTime.command == 1) {
            manualFeedTriggered = true; 
        }
    }
}

// ======================= SCAN FUNCTION =======================
void scanForGateway() {
  Serial.println("Scanning for Gateway (Board 1)...");
  
  memcpy(peerInfo.peer_addr, MAC_ESP_FRONT, 6);
  peerInfo.encrypt = false;

  for (int ch = 1; ch <= 13; ch++) {
    // 1. เปลี่ยน Channel
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);
    
    // 2. อัปเดต Peer
    peerInfo.channel = ch;
    if (esp_now_is_peer_exist(MAC_ESP_FRONT)) {
      esp_now_del_peer(MAC_ESP_FRONT);
    }
    esp_now_add_peer(&peerInfo);

    // 3. ลองส่ง (Ping)
    myData.weight = 0; 
    deliverySuccess = false; 
    
    esp_err_t result = esp_now_send(MAC_ESP_FRONT, (uint8_t *) &myData, sizeof(myData));
    
    // 4. รอผล callback
    delay(100); 

    if (result == ESP_OK && deliverySuccess) {
      Serial.print("FOUND Gateway on Channel: ");
      Serial.println(ch);
      currentChannel = ch;
      connectionEstablished = true;
      return; 
    } else {
      Serial.print("."); 
    }
  }
  Serial.println("\nScan complete. Not found. Retrying...");
}

// ======================= SETUP =======================
void setup_weight() {
  scale.begin(PIN_LOADCELL_DOUT, PIN_LOADCELL_SCK);
  scale.set_scale(calibration_factor);
  // scale.tare(); // เปิดใช้ถ้ามั่นใจว่าตอนเปิดเครื่องไม่มีอะไรวางบนตราชั่ง
}
void setup_DS18B20() {
  sensors.begin();
}
void setup_MQ137() {
  pinMode(PIN_MQ_ANALOG, INPUT);
  pinMode(PIN_MQ_DIGITAL, INPUT);
}
void setup_DHT() {
  dht.begin();
}
void setup_servo() {
  feedServo.attach(SERVO_PIN);
  fastMove(SERVO_CLOSE_POS);
}
void setup_espnow() {
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  esp_now_register_send_cb(OnDataSent);
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));
}

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); 
  Serial.begin(115200);
  Serial.println("\n--- Board 2 (Sender + Auto Feeder) ---");

  // Setup Sensors
  setup_weight();
  setup_DS18B20();
  setup_MQ137();
  setup_DHT();
  setup_servo();
  setup_espnow();
  Serial.println("Setup complete.");  
}

// ======================= LOOP =======================
void loop() {
  // 1. ถ้ายังไม่ Connect -> Scan
  if (!connectionEstablished) {
    scanForGateway();
    if (!connectionEstablished) {
        delay(2000); 
    }
  } else {
    // *** เชื่อมต่อได้แล้ว ทำงานปกติ ***
    checkFeedingSchedule();
    if (manualFeedTriggered) {
        performFeeding();
        manualFeedTriggered = false; // ทำเสร็จแล้วเอาธงลง
    }

    if (millis() - lastSensorUpdate >= UPDATE_INTERVAL) {
      lastSensorUpdate = millis(); // รีเซ็ตเวลา

      // 2.1 อ่านค่า Sensor
      float h, t_dht;
      getDHT(h, t_dht);
      
      myData.tempDS18 = getDS18B20();
      myData.tempDHT = t_dht;
      myData.humidDHT = h;
      myData.ammoniaPPM = getMQ137_Percent();
      myData.weight = getWeight();

      // 2.2 ส่งข้อมูล
      deliverySuccess = false; 
      esp_err_t result = esp_now_send(MAC_ESP_FRONT, (uint8_t *) &myData, sizeof(myData));

      // Debug Print
      // display_sensor_values();
        
      // 2.3 เช็คผลลัพธ์ (Check Ack)
      // การรอตรงนี้เล็กน้อยยอมรับได้ เพื่อความชัวร์ของการส่ง
      delay(50); 
      
      if (result == ESP_OK && deliverySuccess) {
         // ส่งสำเร็จ
         static int failCount = 0; 
         failCount = 0;
      } else {
         // ส่งไม่ผ่าน
         static int failCount = 0;
         failCount++;
         Serial.print("Send Failed! Count: "); Serial.println(failCount);
         
         if (failCount > 10) { // เพิ่มเกณฑ์หน่อย เผื่อพลาดนิดหน่อย
           Serial.println("Lost connection! Rescanning...");
           connectionEstablished = false;
           failCount = 0;
         }
      }
    }
  }
}
