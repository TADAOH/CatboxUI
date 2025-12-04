
#include "HX711.h"

// กำหนดขาเชื่อมต่อ
const int LOADCELL_DOUT_PIN = 18; // Data Pin (DT)
const int LOADCELL_SCK_PIN = 12;  // Clock Pin (SCK)

HX711 scale;

// ตั้งค่าตัวประกอบการสอบเทียบเริ่มต้น (คุณต้องหาค่านี้ด้วยตัวเอง)
// ค่านี้ขึ้นอยู่กับ Load Cell, โมดูล HX711, และแหล่งจ่ายไฟ
// ลองเริ่มต้นด้วยค่าประมาณ 22000.0 หรือ 430.0 แล้วปรับแก้
float calibration_factor = 22000.0; 

void setup() {
  Serial.begin(115200);
  Serial.println("HX711 Load Cell Calibration");
  Serial.println("============================");

  // เริ่มต้น HX711
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);

  // ตั้งค่าตัวประกอบการสอบเทียบ (เพื่อแปลงค่า Raw เป็นหน่วยน้ำหนัก)
  scale.set_scale(calibration_factor);
  
  // รีเซ็ตค่าเป็นศูนย์ (Taring)
  scale.tare();

  Serial.println("Readings set to 0.00. Put a known weight on the scale now.");
}

void loop() {
  // อ่านค่าเฉลี่ย 5 ครั้งเพื่อความเสถียร
  float reading = scale.get_units(5);

  Serial.print("Reading: ");
  Serial.print(reading, 2); // พิมพ์ค่าที่วัดได้ 2 ตำแหน่งทศนิยม
  Serial.print(" g"); 
  
  Serial.print(" | Factor: ");
  Serial.print(calibration_factor);
  Serial.println();

  // คำแนะนำในการสอบเทียบ
  // 1. วางน้ำหนักมาตรฐาน (เช่น 100g) บน Load Cell 
  // 2. ดูค่า 'Reading' หากมันน้อยกว่าน้ำหนักจริง ให้ลดค่า 'Factor'
  // 3. หากมันมากกว่าน้ำหนักจริง ให้เพิ่มค่า 'Factor'
  
  delay(500);
}