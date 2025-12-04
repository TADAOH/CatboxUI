#include <Arduino.h>

// กำหนดขา
#define MQ_ANALOG_PIN 4   // ขา AO
#define MQ_DIGITAL_PIN 5  // ขา DO

// --- ค่าคงที่สำหรับการคำนวณ PPM (Calibration) ---
// RL: ค่าความต้านทานโหลดบนบอร์ดโมดูล (ปกติคือ 10kOhm หรือ 47kOhm แล้วแต่รุ่น)
#define RL_VALUE 10.0     
// R0: ค่าความต้านทานของเซ็นเซอร์ในอากาศบริสุทธิ์ (ต้องแก้เลขนี้หลังเบิร์นเซ็นเซอร์เสร็จ)
// แนะนำ: ตอนแรกให้ลองรันดูค่า Rs ใน Serial Monitor แล้วเอาค่านั้นมาใส่ตรงนี้
#define R0_VALUE 17.40     

// ค่าคงที่จากกราฟ Log-log ของ MQ-137 (สำหรับ Ammonia)
// m (Slope) และ b (Y-intercept)
#define MQ_A 127.79 
#define MQ_B -2.06

void setup() {
  Serial.begin(115200);
  pinMode(MQ_ANALOG_PIN, INPUT);
  pinMode(MQ_DIGITAL_PIN, INPUT);

  Serial.println("MQ-137 Ammonia Sensor Test (Raw + PPM)...");
  Serial.println("Warming up sensor...");
  delay(2000); 
}

void loop() {
  // 1. อ่านค่า Raw Data
  int analogValue = analogRead(MQ_ANALOG_PIN);

  // 2. แปลงเป็น Voltage (ESP32 เทียบกับ 3.3V)
  float voltage = analogValue * (3.3 / 4095.0);

  // 3. คำนวณค่า Rs (Sensor Resistance) ณ ขณะนั้น
  // สูตร: Rs = (Vc / Vout - 1) * RL
  // Vc คือไฟเลี้ยงวงจร (5V) แต่เนื่องจากเราอ่านผ่าน ADC 3.3V 
  // หากต่อแบบ Voltage Divider ปกติ สูตรจะเป็นตามด้านล่างนี้โดยประมาณ
  float rs_resistance = 0;
  if (voltage != 0) {
    // ใช้ 5.0 เพราะ Sensor Heater ใช้ไฟ 5V ในการทำงานหลัก
    rs_resistance = ((5.0 * RL_VALUE) / voltage) - RL_VALUE; 
  }

  // 4. คำนวณ Ratio (Rs/R0)
  float ratio = rs_resistance / R0_VALUE;

  // 5. คำนวณ PPM ตามสูตร: PPM = A * (Rs/R0) ^ B
  float ppm = MQ_A * pow(ratio, MQ_B);

  // 6. อ่านค่า Digital (Alarm)
  int digitalStatus = digitalRead(MQ_DIGITAL_PIN);

  // --- แสดงผล ---
  Serial.print("Raw: ");
  Serial.print(analogValue);
  
  Serial.print(" | Volt: ");
  Serial.print(voltage);
  Serial.print("V");

  Serial.print(" | Rs: ");
  Serial.print(rs_resistance);
  
  Serial.print(" | PPM: ");
  Serial.print(ppm); // ค่านี้จะแม่นยำต่อเมื่อ Calibrate R0 แล้ว

  Serial.print(" | Status: ");
  if (digitalStatus == LOW) { 
    Serial.println("WARNING!");
  } else {
    Serial.println("Normal");
  }

  delay(500); 
}


/*
⚠️ สิ่งที่ต้องทำเพื่อให้ค่า PPM ตรง (Calibration)
ค่า PPM ที่ได้ตอนนี้อาจจะยัง "ไม่ตรง" ทันทีครับ เพราะค่า R0_VALUE ในโค้ดผมใส่ไว้สมมติเป็น 10.0

วิธี Calibrate ให้แม่นยำขึ้น:

Burn-in: ปล่อยเซ็นเซอร์ทำงานในอากาศบริสุทธิ์ (ไม่มีกลิ่นแอมโมเนีย) ทิ้งไว้สัก 20-30 นาที จนกว่าค่า Rs ใน Serial Monitor จะนิ่ง

จดค่า Rs: ดูใน Serial Monitor ว่าค่า Rs นิ่งอยู่ที่เท่าไหร่ (สมมติว่ามันนิ่งที่ 25.4)

แก้โค้ด: กลับมาที่บรรทัด #define R0_VALUE 10.0 ให้เปลี่ยนเลข 10.0 เป็นค่าที่คุณจดได้ (เช่น 25.4)

อัปโหลดใหม่: หลังจากนี้ค่า PPM ในอากาศปกติควรจะใกล้เคียง 0 หรือต่ำมาก และจะพุ่งขึ้นเมื่อเจอก๊าซครับ
*/