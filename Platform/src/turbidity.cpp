#include <Arduino.h>

// ------------------------------------------------------------------
// กำหนดขาเชื่อมต่อ (Pins)
// ------------------------------------------------------------------
// EC Sensor (โดยทั่วไปใช้ขา Analog input)
// แนะนำใช้ขาที่ไม่มีการเชื่อมต่อกับอุปกรณ์อื่นในช่วง Boot (เช่น GPIO 32-39)
const int EC_SENSOR_PIN = 34; // ตัวอย่างใช้ขา GPIO 34 (ADC1_CH6)

// Water Turbidity Sensor (โดยทั่วไปใช้ขา Analog input)
const int TURBIDITY_SENSOR_PIN = 35; // ตัวอย่างใช้ขา GPIO 35 (ADC1_CH7)

// ------------------------------------------------------------------
// ตัวแปรการวัดและการปรับเทียบ (Calibration Variables)
// ------------------------------------------------------------------

// ค่าเฉลี่ยการอ่าน Analog (ADC)
int rawECValue = 0;
int rawTurbidityValue = 0;

// ค่าที่ถูกแปลงเป็นหน่วยจริง (คุณต้องปรับ Calibration Formula ด้วยตนเอง)
float convertedEC = 0.0;
float convertedTurbidity = 0.0;

// ------------------------------------------------------------------
// การตั้งค่า ADC (Analog to Digital Converter)
// ------------------------------------------------------------------
// ESP32 ADC Resolution คือ 12 บิต (0 - 4095)
const int ADC_RESOLUTION = 4095;
const int ADC_BIT = 12;

// แรงดันอ้างอิงของ ESP32 (3.3V)
const float REFERENCE_VOLTAGE = 3.3;

// จำนวนครั้งที่อ่านค่าเพื่อหาค่าเฉลี่ย (ช่วยลด Noise)
const int NUM_READINGS = 10; 

// ------------------------------------------------------------------
// ฟังก์ชันอ่านค่า Analog และหาค่าเฉลี่ย
// ------------------------------------------------------------------
int getAveragedAnalogValue(int pin) {
    int sum = 0;
    for (int i = 0; i < NUM_READINGS; i++) {
        sum += analogRead(pin);
        delay(10); // หน่วงเวลาเล็กน้อยระหว่างการอ่านแต่ละครั้ง
    }
    return sum / NUM_READINGS;
}


void setup() {
    Serial.begin(115200);
    Serial.println("--- EC and Turbidity Sensor Test Start ---");

    // กำหนดค่าการตั้งค่า ADC ของ ESP32
    analogReadResolution(ADC_BIT);
    // ไม่จำเป็นต้องกำหนด pinMode สำหรับขา Analog input บน ESP32
}

void loop() {
    // ------------------------------------------------------------------
    // 1. อ่านค่า EC Sensor
    // ------------------------------------------------------------------
    rawECValue = getAveragedAnalogValue(EC_SENSOR_PIN);

    // ********* การแปลงค่า EC (Calibration Formula) *********
    // ** คุณต้องแทนที่สูตรนี้ด้วยสูตรการปรับเทียบที่ถูกต้องของโมดูล EC Sensor ของคุณ **
    // สูตรนี้เป็นเพียงตัวอย่างการแปลงค่า Voltage:
    float voltageEC = (float)rawECValue * (REFERENCE_VOLTAGE / ADC_RESOLUTION);
    
    // สูตรสมมติเพื่อแปลง Voltage เป็น uS/cm (โดยทั่วไปเป็นความสัมพันธ์เชิงเส้นผกผัน)
    // NOTE: EC sensor บางตัวอาจต้องการการชดเชยอุณหภูมิ (Temperature Compensation)
    convertedEC = voltageEC * 1000.0; // สมมติ 1V = 1000 uS/cm (ค่าสมมติ) 
    
    Serial.print("EC Sensor: ");
    Serial.print("Raw ADC = ");
    Serial.print(rawECValue);
    Serial.print(" (");
    Serial.print(voltageEC, 2);
    Serial.print(" V)");
    Serial.print(", Converted EC = ");
    Serial.print(convertedEC, 2);
    Serial.println(" uS/cm");


    // ------------------------------------------------------------------
    // 2. อ่านค่า Turbidity Sensor
    // ------------------------------------------------------------------
    rawTurbidityValue = getAveragedAnalogValue(TURBIDITY_SENSOR_PIN);

    // ********* การแปลงค่า Turbidity (Calibration Formula) *********
    // ** คุณต้องแทนที่สูตรนี้ด้วยสูตรการปรับเทียบที่ถูกต้องของโมดูล Turbidity Sensor ของคุณ **
    // Turbidity Sensor ส่วนใหญ่ (แบบ Analog) จะให้ค่า Voltage ที่สูงขึ้นเมื่อน้ำใสขึ้น
    float voltageTurbidity = (float)rawTurbidityValue * (REFERENCE_VOLTAGE / ADC_RESOLUTION);
    
    // สูตรสมมติเพื่อแปลง Voltage เป็น NTU (โดยทั่วไปใช้สมการเชิงเส้นหรือพหุนาม)
    // สูตรนี้คือตัวอย่าง:
    convertedTurbidity = -1120.4 * voltageTurbidity * voltageTurbidity + 5742.3 * voltageTurbidity - 4352.9; // (สูตรสมมติสำหรับเซนเซอร์บางรุ่น)
    
    // ตรวจสอบค่า NTU ไม่ให้ติดลบหรือเกินขอบเขต
    if (convertedTurbidity < 0) convertedTurbidity = 0;
    if (convertedTurbidity > 3000) convertedTurbidity = 3000; // ค่าสูงสุดสมมติ

    Serial.print("Turbidity Sensor: ");
    Serial.print("Raw ADC = ");
    Serial.print(rawTurbidityValue);
    Serial.print(" (");
    Serial.print(voltageTurbidity, 2);
    Serial.print(" V)");
    Serial.print(", Converted Turbidity = ");
    Serial.print(convertedTurbidity, 2);
    Serial.println(" NTU");
    
    Serial.println("------------------------------------");
    delay(2000); // อ่านค่าทุก 2 วินาที
}


