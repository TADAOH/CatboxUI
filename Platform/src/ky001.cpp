#include <OneWire.h>          // ไลบรารีสำหรับจัดการโปรโตคอล OneWire
#include <DallasTemperature.h> // ไลบรารีสำหรับจัดการเซ็นเซอร์ DS18B20

// กำหนดหมายเลขขา GPIO ที่ต่อกับ Data Pin ของเซ็นเซอร์ (ขา S)
const int oneWireBus = 4; // สามารถเปลี่ยนเป็นขาอื่นได้ เช่น 13, 14, ฯลฯ

// ตั้งค่าอินสแตนซ์ OneWire เพื่อสื่อสารกับอุปกรณ์ OneWire ทั้งหมด
OneWire oneWire(oneWireBus);

// ส่งต่อการอ้างอิง OneWire ไปยังไลบรารี Dallas Temperature
DallasTemperature sensors(&oneWire);

void setup() {
  Serial.begin(115200);
  Serial.println("Dallas Temperature Sensor (KY-001) Demo");

  // เริ่มต้นไลบรารี DS18B20
  sensors.begin();
  
  // พิมพ์จำนวนเซ็นเซอร์ที่พบในบัส
  Serial.print("Found ");
  Serial.print(sensors.getDeviceCount(), DEC);
  Serial.println(" devices.");
}

void loop() {
  // สั่งให้เซ็นเซอร์ทั้งหมดในบัสเริ่มวัดอุณหภูมิ
  sensors.requestTemperatures(); 

  // อ่านค่าอุณหภูมิจากเซ็นเซอร์ตัวแรกในบัส (ดัชนี 0)
  // .getTempCByIndex(0) คืออุณหภูมิในหน่วยเซลเซียส
  float tempC = sensors.getTempCByIndex(0);
  
  // .getTempFByIndex(0) คืออุณหภูมิในหน่วยฟาเรนไฮต์
  float tempF = sensors.getTempFByIndex(0); 

  // ตรวจสอบว่าค่าที่อ่านได้ถูกต้องหรือไม่
  if(tempC == DEVICE_DISCONNECTED_C) {
    Serial.println("Error: Could not read temperature data.");
  } else {
    // พิมพ์ผลลัพธ์
    Serial.print("Temperature: ");
    Serial.print(tempC);
    Serial.print(" °C | ");
    Serial.print(tempF);
    Serial.println(" °F");
  }

  // หน่วงเวลา 2 วินาที ก่อนวัดครั้งต่อไป
  delay(2000);
}
