#include <Arduino.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "HX711.h"
#include <ESP32Servo.h> 

const int NUM_READINGS = 10; 


//--- Ultrasonic Sensor
const int trigPin = 25;  
const int echoPin = 26;

float currentTemp = 25.0; 
long duration; 
float distanceCm; 

//--- Servo Motor
#define SERVO_PIN 33
Servo myServo;
int speedDelay = 4; 
int servoPos = 0;

edAnalogValue(int pin) {
    long sum = 0;
    for (int i = 0; i < NUM_READINGS; i++) {
        sum += analogRead(pin);
        delay(10);
    }
    return sum / NUM_READINGS;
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
    if (distanceCm > 0 && distanceCm < 20) {
        fastMove(130);
        Serial.println("[Servo] Object Detected! -> 130 deg");
    } else {
        fastMove(0);
        Serial.println("[Servo] No Object. -> 0 deg");
    }
}


void setup() {
    Serial.begin(115200);
    Serial.println("\n--- Starting Front System ---");

    // servo
    myServo.attach(SERVO_PIN);
    myServo.write(0);

    // ultrasonic
    pinMode(trigPin, OUTPUT);
    pinMode(echoPin, INPUT);
    
    delay(1000);
}

void loop() {
    Serial.println("========================================");
    
    readUltrasonic();  
    controlServo();

    Serial.println("========================================");
    delay(1000); 
}
