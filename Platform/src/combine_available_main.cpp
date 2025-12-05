#include <Arduino.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "HX711.h"
#include <ESP32Servo.h> // ต้องมั่นใจว่าติดตั้ง library ESP32Servo แล้ว

// ================================================================
//  SECTION 1: การกำหนดขา (PIN DEFINITIONS) และค่าคงที่ (CONSTANTS)
// ================================================================
const int NUM_READINGS = 10; 

// --- 1. DHT11 (Temperature & Humidity) ---
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// --- 2. DS18B20 (Water Temperature) ---
const int PIN_ONE_WIRE = 15;
OneWire oneWire(PIN_ONE_WIRE);
DallasTemperature sensors(&oneWire);

//--- 8. Ultrasonic Sensor
const int trigPin = 25;  
const int echoPin = 26;

float currentTemp = 25.0; // ค่าเริ่มต้นสมมติ
long duration; 
float distanceCm; 

//---9.Servo Motor
#define SERVO_PIN 33
Servo myServo;
int speedDelay = 4; 
int servoPos = 0;

// ================================================================
//  SECTION 2: ฟังก์ชันช่วยคำนวณ (HELPER FUNCTIONS)
// ================================================================

int getAveragedAnalogValue(int pin) {
    long sum = 0;
    for (int i = 0; i < NUM_READINGS; i++) {
        sum += analogRead(pin);
        delay(10);
    }
    return sum / NUM_READINGS;
}

// ================================================================
//  SECTION 3: ฟังก์ชันอ่านค่าเซ็นเซอร์ (SENSOR FUNCTIONS)
// ================================================================

void readDS18B20() {
    sensors.requestTemperatures();
    float tempC = sensors.getTempCByIndex(0);

    Serial.print("[DS18B20] ");
    if (tempC == DEVICE_DISCONNECTED_C) {
        Serial.println("Error reading sensor!");
        // ถ้าอ่าน DS18B20 ไม่ได้ ให้คงค่าเดิมไว้ หรือจะอ่านจาก DHT แทนก็ได้
    } else {
        currentTemp = tempC; // อัปเดตค่าอุณหภูมิปัจจุบันสำหรับ Ultrasonic
        Serial.print("Temp: "); Serial.print(tempC); Serial.println("°C");
    }
}

void readDHT() {
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    Serial.print("[DHT11]   ");
    if (isnan(h) || isnan(t)) {
        Serial.println("Error reading sensor!");
    } else {
        // ถ้า DS18B20 เสีย อาจจะใช้ค่า t จาก DHT ไปใส่ currentTemp แทนก็ได้
        // currentTemp = t; 
        Serial.print("Humid: "); Serial.print(h); Serial.print("% | ");
        Serial.print("Temp: "); Serial.print(t); Serial.println("°C");
    }
}

void readUltrasonic(){
    // 1. Clear Trig
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    // 2. Trigger
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);
    
    // 3. Read Echo
    duration = pulseIn(echoPin, HIGH);
    
    // 4. Calculate Distance with Temp Compensation
    // สูตร: v = (331.3 + 0.606 * Temp) * 100 / 1000000 -> cm/microsec
    float soundSpeed = (331.3 + (0.606 * currentTemp)) * 0.0001; 

    distanceCm = (duration * soundSpeed) / 2;

    if (distanceCm == 0.0 || distanceCm > 400) { 
        // 0.0 หรือค่าสูงเกินจริง (Ultrasonic ทั่วไปวัดได้ max ~400cm)
        Serial.println("[Distance] Out of range.");
        distanceCm = 0; // ให้ค่าเป็น 0 เพื่อความปลอดภัย
    } else {
        Serial.print("[Distance] ");
        Serial.print(distanceCm);
        Serial.println(" cm");
    }
}

// ================================================================
//  SECTION 4: ฟังก์ชันควบคุม (CONTROL FUNCTIONS)
// ================================================================

void fastMove(int targetPos) {
  if (targetPos == servoPos) return;

  // ถ้า speedDelay เป็น 0 คือสั่งตรงๆ (เสี่ยงหลุดสุด)
  if (speedDelay == 0) {
      myServo.write(targetPos);
      servoPos = targetPos;
      return;
  }

  // ขยับแบบมีจังหวะนิดเดียวเพื่อให้ไฟตามทัน
  if (targetPos > servoPos) {
    for (int i = servoPos; i <= targetPos; i += 2) { // ขยับทีละ 2 องศาเพื่อความไว
      myServo.write(i);
      delay(speedDelay); 
    }
  } else {
    for (int i = servoPos; i >= targetPos; i -= 2) {
      myServo.write(i);
      delay(speedDelay); 
    }
  }
  myServo.write(targetPos); // ย้ำตำแหน่งสุดท้าย
  servoPos = targetPos;

  Serial.println("current pos = " + String(servoPos));
}

void controlServo() {
    // เงื่อนไข: ถ้าระยะน้อยกว่า 20 cm (และมากกว่า 0 เพื่อกันค่า Error)
    if (distanceCm > 0 && distanceCm < 20) {
        fastMove(130);
        Serial.println("[Servo] Object Detected! -> 130 deg");
    } else {
        fastMove(0);
        Serial.println("[Servo] No Object. -> 0 deg");
    }
}

// ================================================================
//  MAIN SETUP & LOOP
// ================================================================
void setup() {
    Serial.begin(115200);
    Serial.println("\n--- Starting System ---");

    // 1. Init Sensors
    dht.begin();
    sensors.begin();
    
    // 2. Init Servo
    myServo.attach(SERVO_PIN);
    myServo.write(0); // เริ่มต้นที่ 0 องศา

    // 3. Init Pins
    pinMode(trigPin, OUTPUT);
    pinMode(echoPin, INPUT);

    // Check Devices
    Serial.print("DS18B20 Found: ");
    Serial.println(sensors.getDeviceCount());
    
    delay(1000);
}

void loop() {
    Serial.println("========================================");
    
    // 1. อ่านค่าจากเซ็นเซอร์
    readDHT();
    readDS18B20();     // อ่านอุณหภูมิน้ำ (และอัปเดตตัวแปร currentTemp)
    readUltrasonic();  // อ่านระยะทาง (ใช้ currentTemp คำนวณ)

    // 2. ควบคุม Servo ตามระยะทาง
    controlServo();

    Serial.println("========================================");
    delay(1000); // หน่วงเวลา 1 วินาที
}
