#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <esp_system.h>

#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// --- ส่วนเสริมสำหรับ Firebase (Token/RTDB) ---
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// 1. ตั้งค่า WiFi
// #define WIFI_SSID "Xiaomi 13T"
// #define WIFI_PASSWORD "taiwmj123"
#define WIFI_SSID "azaza"
#define WIFI_PASSWORD "cmej3842"

// 2. ตั้งค่า Firebase
#define API_KEY "AIzaSyCcwHKwo7pRVI0VXGl-xkSA3rYZqlUaRks"
#define DATABASE_URL "https://catbox-71986-default-rtdb.asia-southeast1.firebasedatabase.app"

// สร้าง Object สำหรับ Firebase
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool signupOK = false;
unsigned long sendDataPrevMillis = 0; // ตัวนับเวลาสำหรับหน่วงการส่ง

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); // ปิด Brownout Detector
  Serial.begin(115200);

  // เชื่อมต่อ WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());

  // ตั้งค่า Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  // Debug: print config to verify values seen by the library
  Serial.print("Firebase API Key: ");
  Serial.println(config.api_key.c_str());
  Serial.print("Firebase DB URL: ");
  Serial.println(config.database_url.c_str());
  delay(200);

  // Diagnostic: print WiFi and config lengths
  Serial.print("WiFi.status(): ");
  Serial.println(WiFi.status());
  Serial.print("api_key length: ");
  Serial.println(strlen(config.api_key.c_str()));
  Serial.print("database_url length: ");
  Serial.println(strlen(config.database_url.c_str()));

  // Initialize Firebase library first, then sign up
  Firebase.reconnectWiFi(true);
  delay(200);
  Serial.print("Firebase.ready(): ");
  Serial.println(Firebase.ready() ? "true" : "false");

  // สมัครสมาชิกแบบ Anonymous (ถ้า Database เปิด Test Mode ไว้จะผ่านฉลุย)
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase Sign up OK");
    signupOK = true;
    Serial.println("Calling Firebase.begin()...");
    Firebase.begin(&config, &auth);
  } else {
    Serial.printf("SignUp failed: %s\n", config.signer.signupError.message.c_str());
  }

  Serial.print("signupOK: ");
  Serial.println(signupOK ? "true" : "false");

  // Seed the random generator (ESP32 specific)
  randomSeed(esp_random());
}

void loop() {
  // เช็กว่า Firebase พร้อมไหม + หน่วงเวลาส่งทุกๆ 3 วินาที (3000 ms)
  if (Firebase.ready() && signupOK && (millis() - sendDataPrevMillis > 3000 || sendDataPrevMillis == 0)) {
    sendDataPrevMillis = millis();

    // --- สร้างข้อมูลจำลอง (Simulate Data) ---
    // สุ่มเลข PPM ระหว่าง 0 ถึง 100
    float fakeFoodLevel = random(0, 10000) / 100.0; 
    
    // สร้างสถานะตามเลขที่สุ่มได้
    String fakeFoodStatus = (fakeFoodLevel > 50.0) ? "WARNING" : "NORMAL";
    // Random boolean: 50% chance true / false
    bool fakeIsCatPresent = (random(0, 2) == 1);

    Serial.print("Sending Data... PPM: ");
    Serial.print(fakeFoodLevel);
    Serial.print(" Status: ");
    Serial.println(fakeIsCatPresent);

    // --- ส่งข้อมูลขึ้น Firebase ---
    // ผมจัด Group ให้เป็นระเบียบตามที่แนะนำไปก่อนหน้านี้ครับ
    
    // 1. ส่งค่า PPM
    if (Firebase.RTDB.setFloat(&fbdo, "SmartCatBox_01/CurrentState/foodLevel", fakeFoodLevel)) {
      Serial.println(" - PPM sent success");
    } else {
      Serial.print(" - PPM failed: ");
      Serial.println(fbdo.errorReason());
    }

    // 2. ส่งค่า Status
    if (Firebase.RTDB.setBool(&fbdo, "SmartCatBox_01/CurrentState/isCatPresent", fakeIsCatPresent)) {
      Serial.println(" - Status sent success");
    } else {
      Serial.print(" - Status failed: ");
      Serial.println(fbdo.errorReason());
    }

    // 3. (แถม) ส่งตัวเลข Timestamp เพื่อให้รู้ว่าข้อมูลไม่อัปเดตค้าง
    Firebase.RTDB.setInt(&fbdo, "SmartCatBox_01/CurrentState/update_count", millis());
    
    Serial.println("--------------------------------");
    delay(1000);
  }
}