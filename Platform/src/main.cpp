#include <Arduino.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "HX711.h"
#include <ESP32Servo.h>


// ================================================================
//  SECTION 1: การกำหนดขา (PIN DEFINITIONS) และค่าคงที่ (CONSTANTS)
// ================================================================

// --- 1. DHT11 (Temperature & Humidity) ---
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);


// --- 2. DS18B20 (Water Temperature) ---
const int PIN_ONE_WIRE = 15;
OneWire oneWire(PIN_ONE_WIRE);
DallasTemperature sensors(&oneWire);


// --- 3. MQ-137 (Ammonia Sensor) ---
#define PIN_MQ_ANALOG 32 //13
#define PIN_MQ_DIGITAL 5
#define RL_VALUE 10.0
#define R0_VALUE 21.85 // june // = Rs
#define MQ_A 127.79
#define MQ_B -2.06


// --- 4. Load Cell (Weight) ---
const int PIN_LOADCELL_DOUT = 18;
const int PIN_LOADCELL_SCK = 22;
HX711 scale;
float calibration_factor = 1.0; // ** อย่าลืมเปลี่ยนค่านี้หลัง Calibrate ** // raw_data / real_weight
// float calibration_factor = 1922.0; // ** อย่าลืมเปลี่ยนค่านี้หลัง Calibrate ** // raw_data / real_weight


// --- 5. Relay & Actuators ---
// const int PIN_RELAY = 19;


// --- 6. LEDs ---
// const int PIN_LED_RED = 14;
// const int PIN_LED_GREEN = 27;


// --- 7. Water Quality Sensors (EC & Turbidity) ---
const int PIN_EC_SENSOR = 34;
const int PIN_TURBIDITY_SENSOR = 35; // analog
const int NUM_READINGS = 10; // จำนวนครั้งที่จะอ่านเพื่อหาค่าเฉลี่ย
const float REFERENCE_VOLTAGE = 3.3; // and ammonia
const int ADC_RESOLUTION = 4095; // and ammonia


//--- 8. Ultrasonic Sensor
const int trigPin = 25;  
const int echoPin = 26;
// // ตัวแปรสำหรับเก็บระยะเวลาและระยะทาง
long duration; // ระยะเวลาการเดินทางของคลื่น (ไมโครวินาที)
float distanceCm; // ระยะทางในหน่วยเซนติเมตร


//---9.Servo Motor
// #define SERVO_PIN 33
// Servo myServo;


// ================================================================
//  SECTION 2: ฟังก์ชันช่วยคำนวณ (HELPER FUNCTIONS)
// ================================================================


// ฟังก์ชันอ่านค่า Analog แบบหาค่าเฉลี่ยเพื่อให้ค่านิ่งขึ้น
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
    } else {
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
        Serial.print("Humid: "); Serial.print(h); Serial.print("% | ");
        Serial.print("Temp: "); Serial.print(t); Serial.println("°C");
    }
}


void readMQ137() {
    int analogValue = analogRead(PIN_MQ_ANALOG);
    float voltage = analogValue * (REFERENCE_VOLTAGE / ADC_RESOLUTION);

    // คำนวณ Rs
    float rs = 0;
    if (voltage != 0) {
        rs = ((5.0 * RL_VALUE) / voltage) - RL_VALUE; // ใช้ 5.0V ตามสเปค Heater
    }

    // คำนวณ PPM
    float ratio = rs / R0_VALUE;
    float ppm = MQ_A * pow(ratio, MQ_B);
    int digitalStatus = digitalRead(PIN_MQ_DIGITAL);

    Serial.print("[MQ-137]  ");
    Serial.print("Raw: "); Serial.print(analogValue); Serial.print(" | ");
    Serial.print("Rs: "); Serial.print(rs); Serial.print(" | ");
    Serial.print("PPM: "); Serial.print(ppm);
    Serial.print(" | Status: "); Serial.println(digitalStatus == LOW ? "WARNING!" : "Normal");
}




void readLoadCell() {
    Serial.print("[Weight]  ");
    if (scale.is_ready()) {
        float weight = scale.get_units(5); // อ่านเฉลี่ย 5 ครั้ง
        Serial.print("Reading: "); Serial.print(weight, 1); Serial.println(" g");
    } else {
        Serial.println("HX711 not found.");
    }
}




// void readWaterQuality() {
//     // --- EC Sensor ---
//     int ecRaw = getAveragedAnalogValue(PIN_EC_SENSOR);
//     float ecVolt = ecRaw * (REFERENCE_VOLTAGE / ADC_RESOLUTION);
//     float ecVal = ecVolt * 1000.0; // สูตรสมมติ

//     Serial.print("[EC]      ");
//     Serial.print("Raw: "); Serial.print(ecRaw);
//     Serial.print(" | Val: "); Serial.print(ecVal, 2); Serial.println(" uS/cm");

//     // --- Turbidity Sensor ---
//     int turbRaw = getAveragedAnalogValue(PIN_TURBIDITY_SENSOR);
//     float turbVolt = turbRaw * (REFERENCE_VOLTAGE / ADC_RESOLUTION);
//     // สูตรสมมติ (Polynomial Equation)
//     float turbVal = -1120.4 * (turbVolt * turbVolt) + 5742.3 * turbVolt - 4352.9;
   
//     // Clamp ค่าไม่ให้ต่ำกว่า 0 หรือเกิน 3000
//     if (turbVal < 0) turbVal = 0;
//     if (turbVal > 3000) turbVal = 3000;

//     Serial.print("[Turbid]  ");
//     Serial.print("Raw: "); Serial.print(turbRaw);
//     Serial.print(" | Val: "); Serial.print(turbVal, 2); Serial.println(" NTU");
// }

void readWaterQuality() {
    // --- 1. อ่านค่า Turbidity ---
    // เรียกใช้ฟังก์ชันหาค่าเฉลี่ย แทน analogRead เพียวๆ
    int turbRaw = getAveragedAnalogValue(PIN_TURBIDITY_SENSOR);
    
    // แปลงเป็น Voltage
    float voltage = turbRaw * (REFERENCE_VOLTAGE / ADC_RESOLUTION);

    // สูตรคำนวณ Turbidity
    float turbidity = -1120.4 * pow(voltage, 2) + 5742.3 * voltage - 4352.9;

    // --- FIX FOR ESP32 (3.3V Logic) ---
    // เนื่องจากน้ำใสให้ไฟ ~4.2V แต่ ESP32 อ่านได้ตันที่ 3.3V 
    // ถ้าเราได้ไฟใกล้ 3.3V (เช่น > 3.2V) ให้ถือว่าเป็นน้ำใส (0 NTU) ไปเลย
    // เพื่อป้องกันสูตรคำนวณผิดว่าน้ำขุ่น (False Dirty)
    if (voltage >= 3.20) {
        turbidity = 0.00; 
    } 
    // ถ้าโวลต์ต่ำกว่า 2.5 แสดงว่าขุ่นมาก (ตามสเปคเซนเซอร์)
    else if (voltage < 2.5) {
        turbidity = 3000.0; 
    }

    // Clamp ค่าติดลบที่เกิดจากการคำนวณคลาดเคลื่อน
    if (turbidity < 0) turbidity = 0;

    Serial.print("[Turbid]  ");
    Serial.print("Raw: "); Serial.print(turbRaw);
    Serial.print(" | Volt: "); Serial.print(voltage);
    Serial.print("V | Val: "); Serial.print(turbidity); Serial.println(" NTU");

    // --- 2. อ่านค่า EC (เพิ่มกลับเข้ามา) ---
    int ecRaw = getAveragedAnalogValue(PIN_EC_SENSOR);
    float ecVolt = ecRaw * (REFERENCE_VOLTAGE / ADC_RESOLUTION);
    Serial.print("[EC]      ");
    Serial.print("Raw: "); Serial.println(ecRaw);
    // (ส่วนคำนวณ EC ต้องใช้สูตรเฉพาะ หรือสอบเทียบเพิ่มเติม)
}


void readUltrasonic(){
  // 1. ทำความสะอาดขา Trig: ส่ง LOW เป็นเวลาสั้นๆ
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
  // 2. ส่งคลื่น Trigger: ส่ง HIGH เป็นเวลา 10 ไมโครวินาที
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);
  // 3. วัดระยะเวลาการเดินทางของคลื่น
    duration = pulseIn(echoPin, HIGH);
    distanceCm = duration * 0.017;
  // 4. คำนวณระยะทาง
    // สูตร: ระยะทาง = (ระยะเวลา * ความเร็วเสียง) / 2
    // ความเร็วเสียงในอากาศประมาณ 340 m/s หรือ 0.034 cm/µs
    // เนื่องจากคลื่นเดินทางไป-กลับ จึงต้องหาร 2
    // distanceCm = duration * 0.034 / 2
    distanceCm = duration * 0.017;
  // 5. พิมพ์ผลลัพธ์
    if (distanceCm == 0.0) {
      // 0.0 มักหมายถึง pulseIn() หมดเวลาการรอ (ไม่มีคลื่นสะท้อนกลับมา)
      Serial.println("[Distance] Out of range or no echo detected.");
    } else {
      Serial.print("[Distance] ");
      Serial.print(distanceCm);
      Serial.println(" cm");
    }
}



// void readServo(){
//   for (int pos = 0; pos <= 180; pos += 1) {
//     myServo.write(pos);
//     delay(5);  // น้อย = เร็ว
//   }
//   // หมุนกลับเต็มสปีด 180 -> 0
//   for (int pos = 180; pos >= 0; pos -= 1) {
//     myServo.write(pos);
//     delay(5);  // น้อย = เร็ว
//   }
// }



// ================================================================
//  SECTION 4: ฟังก์ชันทดสอบอุปกรณ์ (ACTUATOR TEST)
// ================================================================



// void runSystemTest() {
//     // ส่วนนี้จะหน่วงเวลา Loop รวมประมาณ 2-3 วินาที
//     // ถ้าใช้งานจริง ควรเขียน Logic แยก (เช่น ถ้าก๊าซเกินกำหนด ค่อยเปิด Relay)
   
//     // Relay Test
//     Serial.println("[System]  Relay ON");
//     digitalWrite(PIN_RELAY, HIGH);
   
//     // LED Blink
//     digitalWrite(PIN_LED_RED, HIGH);
//     delay(5000); // หน่วง 1 วินาที
   
//     Serial.println("[System]  Relay OFF");
//     digitalWrite(PIN_RELAY, LOW);
//     digitalWrite(PIN_LED_RED, LOW);
   
//     digitalWrite(PIN_LED_GREEN, HIGH);
//     delay(5000); // หน่วง 1 วินาที
//     // digitalWrite(PIN_LED_GREEN, LOW);
// }








// ================================================================
//  MAIN SETUP & LOOP
// ================================================================




void setup() {
    Serial.begin(115200);
    Serial.println("\n--- Starting Combined Sensor System ---");


    // 1. Init Sensors
    dht.begin();
    sensors.begin();
   
    // load cell
    scale.begin(PIN_LOADCELL_DOUT, PIN_LOADCELL_SCK);
    scale.set_scale(calibration_factor);
    scale.tare();

    // myServo.attach(SERVO_PIN);


    // 2. Init Pins
    pinMode(PIN_MQ_ANALOG, INPUT); // ammonia
    pinMode(PIN_MQ_DIGITAL, INPUT); // ammonia
    // pinMode(PIN_RELAY, OUTPUT); // relay
    // pinMode(PIN_LED_RED, OUTPUT); // led
    // pinMode(PIN_LED_GREEN, OUTPUT); // led
    pinMode(trigPin, OUTPUT); // ultrasonic
    pinMode(echoPin, INPUT); // ultrasonic
    pinMode(PIN_TURBIDITY_SENSOR, INPUT); // turbidity

    // 3. Turbidity / ADC Config
    analogReadResolution(12); // ESP32 Default is 12-bit (0-4095)

    // Check Devices
    Serial.print("DS18B20 Found: ");
    Serial.println(sensors.getDeviceCount());
   
    delay(1000);
}


void loop() {
    Serial.println("========================================");
   
    // 1. อ่านค่าจากเซ็นเซอร์ต่างๆ
    readDS18B20();
    readDHT();
    readMQ137();
    readWaterQuality(); // EC & Turbidity
    readLoadCell();
    readUltrasonic();
    // readServo();

    // 2. ทำงานเกี่ยวกับอุปกรณ์ควบคุม (Relay/LED)
    // runSystemTest();


    Serial.println("========================================");
    // หน่วงเวลารวมก่อนเริ่มรอบใหม่ (ไม่ต้องเยอะมาก เพราะมี delay ใน test แล้ว)
    delay(1000);
}





