// #include <Arduino.h>
// #include <WiFi.h>
// #include <WiFiClient.h>
// #include <Wire.h>
// #include <SoftwareSerial.h>
// #include <ESP_Google_Sheet_Client.h>
// #include <ESP32Servo.h>

// // ky001
// #include <OneWire.h>
// #include <DallasTemperature.h> 

// // ky015
// #include <DHT.h>

// // loadCell
// #include "HX711.h"

// /* RT TX  */
// // #define TxPin 22
// // #define RxPin 23

// // --- SENSOR SETUP

// // ky001
// const int oneWireBus = 21;
// OneWire oneWire(oneWireBus);
// DallasTemperature sensors(&oneWire);

// // ky011
// const int redPin = 23; 
// const int greenPin = 22;

// const int LED_ON = HIGH; 
// const int LED_OFF = LOW;

// // ky015
// const int DHTPIN = 19;         
// #define DHTTYPE DHT11     
// DHT dht(DHTPIN, DHTTYPE);
// float humidity, temp;

// // Ultra Sonic
// const int trigPin = 5; 
// const int echoPin = 18;
// long duration;
// float distanceCm;

// // loadCell
// const int LOADCELL_DOUT_PIN = 5;
// const int LOADCELL_SCK_PIN = 4;
// HX711 scale;
// float calibration_factor = 22000.0;

// // Ammonia
// const int MQ_ANALOG_PIN = 4;
// const int MQ_DIGITAL_PIN = 5; 

// const int RL_VALUE = 10.0;     
// const int R0_VALUE = 17.40;     
// const int MQ_A = 127.79; 
// const int MQ_B = -2.06;

// // Servo
// const int SERVO_PIN = 5;
// Servo myServo;

// // --- SENSOR SETUP

// // SoftwareSerial anotherSerial(RxPin, TxPin);



// // WiFi Setup
// char ssid[] = "Xiaomi 13T"; 
// char password[] = "taiwmj123"; 


// #define PROJECT_ID "embedcathouse"
// //https://docs.google.com/spreadsheets/d/1LkQEL09YxttXqSv7UVxZVtOcmZT2BtSCNkF6G78Vi24/edit?usp=sharing
// const char spreadsheetId[] = "1LkQEL09YxttXqSv7UVxZVtOcmZT2BtSCNkF6G78Vi24";
// // Service Account's client email
// #define CLIENT_EMAIL "cathouse-sheet-writer@embedcathouse.iam.gserviceaccount.com"
// // Service Account's private key
// const char PRIVATE_KEY[] PROGMEM = "-----BEGIN PRIVATE KEY-----\nMIIEvgIBADANBgkqhkiG9w0BAQEFAASCBKgwggSkAgEAAoIBAQDsx2m7WOOYOE1e\nPdNA4kuf0og9ngFQKCgmW2yBg+1tmHjOiV0fEFAnGWtPY0nw3eO+HEnR1Igiykqs\nw3O6wXyjc48iiy1tiuVBvv6LZD8ogMg/hDGHZHOK1hAMc97Dg+XkLYs092RSkE+c\nhQ2ZZwOyszFjdRwNK4TUza0EwvDAJ3cM/iWwl8iX3oMrXAIlv/C5Ilb7EguunVhA\nHPJd+v/eltn9zcek8TUBCvFqxVu6QgBoIbrC4HNoeTodGUKGTacsMvoet68FffAz\nLJI5eOPTg0UtuajPbjLcxmVSPR/g4MzZNjDoAz1XzXjOWLWubSV7Sbw7Ha54rbmO\nBA9CCF8nAgMBAAECggEAJGK0fcS4HNEyGnRXvVXJF0NMCmP4ga/aE6Li9rgmSTwv\n/FUhiT+BgbCnS+jPGQOQFsvUEDmfvfDmLsxOQXmwRJHiggVvMrEwb70A8ryx8/Bu\nVUxkLBEkrEYe6zr3FYZ0Um8pQDdwJDvm7/+GSneJGvHsegMqD2ALpoQAvYWTZ4Od\nXKWSVUFujwQLc0mq34MYCv7oV5t1xQEQESlIsyx85ktr+5SmEgXmkvf/C1w1hKs9\nio3dnjMAoMxiunycJiu2wTpYxhj2oKhvfcIo/zdOnAfw6R2tAjUGFNSjPJxzj3Ef\nxqWp9Rc75r7G8c67r41oGv8WmPFVkH9yy6ncNdANOQKBgQD40WjqlWzGq6A05xt8\n+nh0W4IkY084ceJfAP9uadQPfqgC5TOLTiORhndD4mux8X5qFYaT7XAZ04qyB7Nu\nmyNiBbLag9V74fAwQrknjGwYsJZH+4AwhWj4cS6co+4woS5pxVfAwjNhDbjunQZT\nNxGgcTIYjDL+E5MdAXqP6GR0NQKBgQDznQsGhHyvZlFoy8+0StNheDdB21tIJ7z0\nXDy1bxN9vPxUuCUPgePdkNRyS8tkq/HE5X7A814G3ygK5UuhKVG/n4UukNl84/pW\nkga0IPsOG7fQGbsHrwLoXqlY2qXdbrSeT5f1tUZd0+m9wQbMw2+PGGYLI9KnmqMb\nXTb2pvw5awKBgQCyU5N4HSPat4KYp9IhnnnaGwOJBMvwTl7JbDOldJ+Rg1ryyEZK\n3vPLBq5PruU0oTnS2h6bwp6HQ/+xXKeS7AlN5Xur9LR6lxHH5OpCl/eZMmZirLPR\nEqyK8sNPbIX3wG09TTx5YDXmpykViuDPnzY44SfgRAr/4hObxEWNAieMyQKBgHO6\nLcup0oWMaK4M7B2s0h/iePWLHCD557R5wMk7/BlmVsR0Of7U6IePzqyBPx0S5aZw\nkzdcJVXEWwRaCwSDWXdbc2w8mWTP9FN9yTt202zPVBHCt2ueAxaaKX6xV8wKVDlE\nfF7X/5aBHe/rq6xIR03F/GvcV60RM9zC+mJPz1ADAoGBAMMElZWI+v7UfN4eKo18\npzk2tl6C2fcmM2mGJCIalJQWOTf4yQmS40sSS1LyfvDJFQX+v6FG9M9hE9UEmnY/\nEGApoFe+kLVafE/+ZGtSKFKiGNfGbZjTcNNlu3CTJOaqFmGjkOqqV39T7e2iQbG3\nRFnSKVRm8GJ3rqt9YIrQ5lZg\n-----END PRIVATE KEY-----\n";



// // Token Callback function
// // NTP server to request epoch time
// // const char* ntpServer = "pool.ntp.org";
// const char* ntpServer = "";

// void setup() {
//   Serial.begin(115200);
// 	// anotherSerial.begin(19200);

//   // ky001
//     sensors.begin();

//   // ky011
//   pinMode(redPin, OUTPUT);
//   pinMode(greenPin, OUTPUT);

//   // ky015
// 	dht.begin();

//   // Ultra Sonic
//   pinMode(trigPin, OUTPUT); 
//   pinMode(echoPin, INPUT); 

//   // loadCell
//   scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
//   scale.set_scale(calibration_factor);
//   scale.tare();

//   // Ammonia
//   pinMode(MQ_ANALOG_PIN, INPUT);
//   pinMode(MQ_DIGITAL_PIN, INPUT);

// 	// Servo
//   myServo.attach(SERVO_PIN);

// 	/* Connecting to WIFI */
// 	Serial.print("Connecting to ");
//   Serial.println(ssid);
// WiFi.begin(ssid, password); // เริ่มต้นเชื่อมต่อ WiFi

//   // while (WiFi.status() != WL_CONNECTED) { // วนลูปหากยังเชื่อมต่อ WiFi ไม่สำเร็จ
//   //     delay(500);
//   //     Serial.print(".");
//   // }
  
//   Serial.println("");
//   Serial.println("WiFi connected");
//   Serial.println("IP address: ");
//   Serial.println(WiFi.localIP().toString());

//   initTime();


// 	/*---------------------------*/
// 	/* Line Notify Connection */
// 	/*---------------------------*/

// 	//------Google Sheet Setup------//
//   GSheet.printf("ESP Google Sheet Client v%s\n\n", ESP_GOOGLE_SHEET_CLIENT_VERSION);
//   GSheet.setPrerefreshSeconds(10 * 60);

//   // Begin the access token generation for Google API authentication
//   GSheet.begin(CLIENT_EMAIL, PROJECT_ID, PRIVATE_KEY);
//   //------Google Sheet Setup------//
// }




// void initTime() {
//     configTime(7 * 3600, 0, ntpServer); // ตั้งค่า Timezone เป็น +7
//     struct tm timeinfo;
//     if (!getLocalTime(&timeinfo)) {
//         Serial.println("Failed to obtain time");
//     } else {
//         Serial.println(&timeinfo, "Current Time: %A, %B %d %Y %H:%M:%S");
//     }
// }


// unsigned long lastTime = 0;
// unsigned long timerDelay = 30000; // 30sec

// void saveDataToSheet(){
//     // ตรวจสอบสถานะการเชื่อมต่อ Google Sheet Client
//     bool ready = GSheet.ready();


//     if (ready && millis() - lastTime > timerDelay){
//         lastTime = millis();




//         // จำลองการเปลี่ยนแปลงของข้อมูล
//         // mock_temp += 0.1;
//         // mock_humidity += 0.2;
//         // mock_heatIndex = mock_temp + (mock_humidity / 5.0); // คำนวณ Heat Index อย่างง่าย




//         Serial.println("\n--- Append spreadsheet values ---");


//         FirebaseJson response;
//         FirebaseJson valueRange;

//         // ดึง timestamp ปัจจุบัน
//         time_t timestamp;
//         time(&timestamp);
//         // timestamp += 7 * 3600; // ใน initTime() จัดการ timezone แล้ว แต่ถ้าระบบเวลาไม่ได้ต้องเปิดบรรทัดนี้




//         valueRange.add("majorDimension", "COLUMNS");
//         // [0] Timestamp
//         valueRange.set("values/[0]/[0]", ctime(&timestamp));
//         // [1] Humidity
//         //valueRange.set("values/[1]/[0]", mock_humidity);  เปลี่ยนเป็นค่าจริง
//         // [2] Temperature
//         //valueRange.set("values/[2]/[0]", mock_temp); เปลี่ยนเป็นค่าจริง
//         // [3] Heat Index
//         //valueRange.set("values/[3]/[0]", mock_heatIndex); เปลี่ยนเป็นค่าจริง
       
//         // ส่งข้อมูลไปยัง Sheet1 (ต้องตรวจสอบว่า Google Sheet มี Sheet1 อยู่จริง)
//         bool success = GSheet.values.append(&response , spreadsheetId , "sheet1" , &valueRange);
       
//         if (success){
//             Serial.println("✅ Data sent successfully.");
//             response.toString(Serial, true);
//             valueRange.clear();
//         }
//         else{
//             Serial.println("❌ Failed to send data.");
//             Serial.print("Reason: ");
//             Serial.println(GSheet.errorReason());
//         }
//   }
// }












// void read_ky001() {
//   sensors.requestTemperatures(); 

//   float tempC = sensors.getTempCByIndex(0);

//   if(tempC == DEVICE_DISCONNECTED_C) {
//     Serial.println("Error: Could not read temperature data.");
//   } else {
//     Serial.print("Temperature: ");
//     Serial.print(tempC);
//     Serial.print(" °C | ");
//   }

//   // anotherSerial.println("ky001_t=" + String(tempC));
// 	// delay(100);
// }

// void read_ky015() {
// 	// DHT 22 วัดควา?มชื้น  (OK)
// 	humidity = dht.readHumidity();
// 	temp = dht.readTemperature(false); // Temp in Celcius
	
//   if (isnan(humidity) || isnan(temp)) {
//     Serial.println("Error reading DHT11!");
//   } else {
//     Serial.print("DHT11 - Humidity: ");
//     Serial.print(humidity);
//   }

// 	// anotherSerial.println("ky015_h=" + String(humidity)); // Send to gateway board
// 	// delay(100);
// }

// void read_ultraSonic() {
//   digitalWrite(trigPin, LOW);
//   delayMicroseconds(2); 

//   digitalWrite(trigPin, HIGH);
//   delayMicroseconds(10); 
//   digitalWrite(trigPin, LOW);

//   duration = pulseIn(echoPin, HIGH); 

//   // คำนวณระยะทาง
//   // สูตร: ระยะทาง = (ระยะเวลา * ความเร็วเสียง) / 2
//   // ความเร็วเสียงในอากาศประมาณ 340 m/s หรือ 0.034 cm/µs
//   // เนื่องจากคลื่นเดินทางไป-กลับ จึงต้องหาร 2
//   // distanceCm = duration * 0.034 / 2
//   distanceCm = duration * 0.017; 

//   // 5. พิมพ์ผลลัพธ์
//   if (distanceCm == 0.0) {
//     Serial.println("Distance: Out of range or no echo detected.");
//   } else {
//     Serial.print("Distance: ");
//     Serial.print(distanceCm);
//     Serial.println(" cm");
//   }

//   // anotherSerial.println("ultraSonic=" + String(distanceCm)); // Send to gateway board
// 	// delay(100);
// }

// void read_loadCell() {
//   float reading = scale.get_units(5);

//   Serial.print("Reading: ");
//   Serial.print(reading, 2); 
//   Serial.print(" g"); 
  
//   Serial.print(" | Factor: ");
//   Serial.print(calibration_factor);
//   Serial.println();

//   // anotherSerial.println("ultraSonic=" + String(calibration_factor)); // Send to gateway board
// 	// delay(100);
// }

// void read_Ammonia() {
//   int analogValue = analogRead(MQ_ANALOG_PIN);

//   float voltage = analogValue * (3.3 / 4095.0);
//   float rs_resistance = 0;
//   if (voltage != 0) {
//     rs_resistance = ((5.0 * RL_VALUE) / voltage) - RL_VALUE; 
//   }
//   float ratio = rs_resistance / R0_VALUE;
//   float ppm = MQ_A * pow(ratio, MQ_B);
//   int digitalStatus = digitalRead(MQ_DIGITAL_PIN);

//   // --- แสดงผล ---
//   Serial.print("Raw: ");
//   Serial.print(analogValue);
  
//   Serial.print(" | Volt: ");
//   Serial.print(voltage);
//   Serial.print("V");

//   Serial.print(" | Rs: ");
//   Serial.print(rs_resistance);
  
//   Serial.print(" | PPM: ");
//   Serial.print(ppm);

//   Serial.print(" | Status: ");
//   if (digitalStatus == LOW) { 
//     Serial.println("WARNING!");
//   } else {
//     Serial.println("Normal");
//   }
//   // anotherSerial.println("ammonia_r =" + String(analogValue)); 
// 	// delay(100);
//   // anotherSerial.println("ammonia_v =" + String(voltage)); 
// 	// delay(100);
//   // anotherSerial.println("ammonia_rs =" + String(rs_resistance));
// 	// delay(100);
//   // anotherSerial.println("ammonia_ppm =" + String(ppm));
// 	// delay(100);
// }

// unsigned long lasttime_ky001 = 0;
// unsigned long lasttime_ky015 = 0;
// unsigned long lasttime_ultraSonic = 0;
// unsigned long lasttime_loadCell = 0;

// unsigned long lastSaveDataTime = 0;
// unsigned long delayTime = 5000;

// void loop() {
//     unsigned long currentTime = millis();

//     if (currentTime - lasttime_ky001 >= delayTime) {
//         lasttime_ky001 = currentTime;
//         read_ky001();
//     }

//     if (currentTime - lasttime_ky015 >= delayTime) {
//         lasttime_ky015 = currentTime;
//         read_ky015();
//     }

//     // if (currentTime - lasttime_ultraSonic >= delayTime) {
//     //     lasttime_ultraSonic = currentTime;
//     //     read_ultraSonic();
//     // }

//     // if (currentTime - lasttime_loadCell >= delayTime) {
//     //     lasttime_loadCell = currentTime;
//     //     read_ultraSonic();
//     // }
//     saveDataToSheet();
//     GSheet.ready();

    
// }









#include <Arduino.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#define DHTPIN 2          // ขาที่ต่อกับสัญญาณ DHT11
#define DHTTYPE DHT11     // ประเภทเซ็นเซอร์ DHT
DHT dht(DHTPIN, DHTTYPE);

const int oneWireBus = 4; // ขาที่ต่อกับ DS18B20
OneWire oneWire(oneWireBus);
DallasTemperature sensors(&oneWire);

void setup() {
  Serial.begin(115200);
  Serial.println("Combined Sensor Demo (DHT11 + DS18B20)");

  // เริ่มต้นเซ็นเซอร์
  dht.begin();
  sensors.begin();

  // แสดงจำนวนเซ็นเซอร์ DS18B20
  Serial.print("Found ");
  Serial.print(sensors.getDeviceCount(), DEC);
  Serial.println(" DS18B20 devices.");
}

void loop() {
  float humidity = dht.readHumidity();
  float tempDHT = dht.readTemperature();  

  if (isnan(humidity) || isnan(tempDHT)) {
    Serial.println("Error reading DHT11!");
  } else {
    Serial.print("DHT11 - Humidity: ");
    Serial.print(humidity);
    Serial.print(" % | Temperature: ");
    Serial.print(tempDHT);
    Serial.println(" °C");
  }

  sensors.requestTemperatures(); 
  float tempDS = sensors.getTempCByIndex(0);
  
  if(tempDS == DEVICE_DISCONNECTED_C) {
    Serial.println("Error reading DS18B20!");
  } else {
    Serial.print("DS18B20 - Temperature: ");
    Serial.print(tempDS);
    Serial.print(" °C | ");
    Serial.print(sensors.getTempFByIndex(0));
    Serial.println(" °F");
  }

  Serial.println("-------------------------------");
  delay(2000); // หน่วงเวลา 2 วินาที
}


