#include <Arduino.h>
#include <ESP32Servo.h>

#define SERVO_PIN 33
Servo myServo;

int servoPos = 0; 

// ============================================
// ปรับความเร็วตรงนี้ (ยิ่งน้อย ยิ่งเร็ว)
// 0 = เร็วสุด (กระชากไฟแรงสุด มีโอกาสหลุดสูง)
// 3-5 = เร็วมาก แต่ช่วยซับแรงกระชากได้ (แนะนำเริ่มที่ 5 แล้วลดลงเรื่อยๆ จนกว่าจะหลุด)
// 15 = นุ่มนวล (ปลอดภัยสุด)
// ============================================
int speedDelay = 4; 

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

void controlServoManual() {
  if (Serial.available() > 0) {
    char command = Serial.read(); 

    if (command == 'o') {
       Serial.println("Opening Fast...");
       fastMove(130);
       Serial.println("move done.");
    }
    else if (command == 'c') {
       Serial.println("Closing Fast...");
       fastMove(0);
       Serial.println("move done.");
    }
    // เพิ่มคำสั่งทดสอบรัวๆ
    else if (command == 't') {
        Serial.println("Test Rapid Open/Close");
        Serial.println("Opening Fast...");
        fastMove(130);
        delay(200); // พักนิดนึงให้ไฟกลับมาเต็ม
        Serial.println("Closing Fast...");
        fastMove(0);
        Serial.println("move done.");
    }

    while(Serial.available() > 0) { Serial.read(); }
  }
}

void setup() {
    Serial.begin(115200);
    Serial.println("\n--- Fast Servo Tuner ---");
    Serial.println("Type 'o' (Open), 'c' (Close), 't' (Test Rapid)");

    myServo.setPeriodHertz(50);
    myServo.attach(SERVO_PIN, 500, 2400);
    myServo.write(servoPos);
    delay(500);
}

void loop() {
    controlServoManual();
    delay(10); 
}
