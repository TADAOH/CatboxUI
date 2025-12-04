#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <SoftwareSerial.h>
#include <Firebase_ESP_Client.h>
#include <esp_system.h>

#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// --- 1. SENSOR LIBRARIES ---
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// --- Pins Constant & Firebase/Telegram Config ---
int TxPin = 22;
int RxPin = 23;

#define WIFI_SSID "azaza"
#define WIFI_PASSWORD "cmej3842"
#define API_KEY "AIzaSyCcwHKwo7pRVI0VXGl-xkSA3rYZqlUaRks"
#define DATABASE_URL "https://catbox-71986-default-rtdb.asia-southeast1.firebasedatabase.app"
#define DB_PATH "SmartCatBox_01/CurrentState/" // Path หลัก

// --- Global Constant Paths (ใช้ const char* โดยตรง) ---
const char* PATH_FOOD_DISTANCE = DB_PATH "foodDistanceCM";
const char* PATH_IS_CAT_PRESENT = DB_PATH "isCatPresent";
const char* PATH_AIR_TEMP = DB_PATH "airTempC";
const char* PATH_HUMIDITY = DB_PATH "humidityP";
const char* PATH_AMMONIA = DB_PATH "ammoniaPPM";
const char* PATH_TURBIDITY = DB_PATH "turbidityNTU";
const char* PATH_LAST_UPDATE = DB_PATH "lastUpdate";


// --- 3. Telegram Configuration ---
String BOTtoken = "8535693734:AAHKYcNwIM7gJulTf1Xtp4dNxbBBCy8c2Bg"; 
String CHAT_ID = "-1003452411351";
const float LOW_FOOD_THRESHOLD = 50.0; 

// --- Firebase Objects ---
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
bool signupOK = false;

// --- Telegram & Serial Objects ---
SoftwareSerial anotherSerial(RxPin, TxPin);
WiFiClientSecure clientTCP;
UniversalTelegramBot bot(BOTtoken, clientTCP);
char ssid[] = WIFI_SSID;
char password[] = WIFI_PASSWORD; 

// --- Timing Variables ---
unsigned long sendDataPrevMillis = 0;
unsigned long checkTelegramMillis = 0;
bool lowFoodAlertSent = false;

// ================================================================
// SECTION 1: SENSOR DEFINITIONS AND CONSTANTS 
// (UNCHANGED)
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
#define PIN_MQ_ANALOG 32
#define PIN_MQ_DIGITAL 5
#define RL_VALUE 10.0
#define R0_VALUE 21.85
#define MQ_A 127.79
#define MQ_B -2.06

// --- 4. Water Quality Sensors (EC & Turbidity) ---
const int PIN_EC_SENSOR = 34; 
const int PIN_TURBIDITY_SENSOR = 35; 
const int NUM_READINGS = 10; 
const float REFERENCE_VOLTAGE = 3.3; 
const int ADC_RESOLUTION = 4095; 

//--- 5. Ultrasonic Sensor
const int trigPin = 25;  
const int echoPin = 26;

// --- Global Sensor Value Storage 
struct SensorData {
    float airTemp;
    float humidity;
    float waterTemp;
    float ammoniaPPM;
    float turbidityNTU;
    float foodDistanceCM;
    bool isCatPresent; 
};
SensorData currentSensorData;


// ================================================================
// SECTION 2: HELPER & SENSOR FUNCTIONS 
// (UNCHANGED)
// ================================================================

int getAveragedAnalogValue(int pin) {
    long sum = 0;
    for (int i = 0; i < NUM_READINGS; i++) {
        sum += analogRead(pin);
        delay(10);
    }
    return sum / NUM_READINGS;
}

float getAirTemperature() {
    return dht.readTemperature();
}

float getHumidity() {
    return dht.readHumidity();
}

float getWaterTemperature() {
    sensors.requestTemperatures();
    return sensors.getTempCByIndex(0);
}

float getAmmoniaPPM() {
    int analogValue = analogRead(PIN_MQ_ANALOG);
    float voltage = analogValue * (REFERENCE_VOLTAGE / ADC_RESOLUTION);

    float rs = 0;
    if (voltage != 0) {
        rs = ((5.0 * RL_VALUE) / voltage) - RL_VALUE;
    }

    float ratio = rs / R0_VALUE;
    float ppm = MQ_A * pow(ratio, MQ_B);
    return ppm;
}

float getTurbidityNTU() {
    int sensorValue = analogRead(PIN_TURBIDITY_SENSOR);
    float voltage = sensorValue * (3.3 / 4095.0);
    float turbidity = -1120.4 * pow(voltage, 2) + 5742.3 * voltage - 4352.9;
    
    if (voltage < 2.5) {
        turbidity = 3000.0;
    } else if (turbidity < 0) {
        turbidity = 0.0;
    }
    return turbidity;
}

float getFoodDistance() {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);
    long duration = pulseIn(echoPin, HIGH);
    float distanceCm = duration * 0.017;

    return distanceCm;
}

void readAllSensors() {
    currentSensorData.airTemp = getAirTemperature();
    currentSensorData.humidity = getHumidity();
    currentSensorData.waterTemp = getWaterTemperature();
    currentSensorData.ammoniaPPM = getAmmoniaPPM();
    currentSensorData.turbidityNTU = getTurbidityNTU();
    currentSensorData.foodDistanceCM = getFoodDistance();

    currentSensorData.isCatPresent = (currentSensorData.foodDistanceCM < 10.0);
}


// ==========================================================
// FIREBASE & TELEGRAM FUNCTION PROTOTYPES
// (UNCHANGED)
// ==========================================================

void processCommand(String command);
void sendTelegramCommand(String command);
void sendFirebaseData();
void checkLowFoodAlert(float currentLevel);
void firebaseSetup();

// ==========================================================
// MAIN SETUP & LOOP
// (UNCHANGED)
// ==========================================================

void setup() {
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); 
    Serial.begin(115200); 
    anotherSerial.begin(19200);

    // 1. Init Pins
    pinMode(PIN_MQ_ANALOG, INPUT);
    pinMode(PIN_MQ_DIGITAL, INPUT);
    pinMode(trigPin, OUTPUT);
    pinMode(echoPin, INPUT);
    pinMode(PIN_TURBIDITY_SENSOR, INPUT);
    analogReadResolution(12);

    // 2. Init Sensors
    dht.begin();
    sensors.begin();
    Serial.print("DS18B20 Found: ");
    Serial.println(sensors.getDeviceCount());

    // 3. Init WiFi & Firebase
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    Serial.print("Connecting To WiFi Network .");
    while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(300);
    }
    Serial.println("\nConnected To The WiFi Network");
    Serial.print("Connected with IP: ");
    Serial.println(WiFi.localIP());

    firebaseSetup();

    // 4. Init Telegram
    clientTCP.setInsecure();
    bot.sendMessage(CHAT_ID, "🟢 Cat Box Gateway Online!", "");
}

void loop() {
    // 1. ส่งข้อมูลจริงไป Firebase ทุก 3 วินาที
    if (Firebase.ready() && signupOK && (millis() - sendDataPrevMillis > 3000)) {
        sendDataPrevMillis = millis();
        readAllSensors(); // อ่านค่าจริงจากเซ็นเซอร์
        sendFirebaseData();
    }

    // 2. ตรวจสอบ Serial Input
    if (anotherSerial.available() > 0) {
        String sensorOutput = anotherSerial.readStringUntil('\n');
        processCommand(sensorOutput);
    }

    // 3. จัดการคำสั่งจาก Telegram (ทุก 5 วินาที)
    if (millis() - checkTelegramMillis > 5000) { 
        checkTelegramMillis = millis();
        int numNewMessages = bot.getUpdates(bot.last_message_received + 1);

        for (int i = 0; i < numNewMessages; i++) {
            String chat_id = String(bot.messages[i].chat_id);
            if (chat_id == CHAT_ID) {
                String text = bot.messages[i].text;
                Serial.print("Telegram Received: ");
                Serial.println(text);
                
                if (text == "/status") {
                    sendTelegramCommand("/status_report"); // เรียกใช้ฟังก์ชันส่งรายงาน
                }
            }
        }
    }

    delay(10);
}

// ==========================================================
// FIREBASE FUNCTIONS
// ==========================================================

void firebaseSetup() {
    config.api_key = API_KEY;
    config.database_url = DATABASE_URL;

    Firebase.reconnectWiFi(true);
    
    Serial.println("Starting Firebase Sign Up...");

    if (Firebase.signUp(&config, &auth, "", "")) {
        Serial.println("Firebase Sign up OK");
        signupOK = true;
        Firebase.begin(&config, &auth);
    } else {
        Serial.printf("SignUp failed: %s\n", config.signer.signupError.message.c_str());
        Firebase.begin(&config, &auth);
    }
}

void sendFirebaseData() {
    // --- ส่งข้อมูลจริงขึ้น Firebase (จาก struct currentSensorData) ---
    float foodLevel = currentSensorData.foodDistanceCM; 
    bool isCatPresent = currentSensorData.isCatPresent;

    Serial.print("Sending Real Data... Distance: ");
    Serial.print(foodLevel);
    Serial.print(" Cat Present: ");
    Serial.println(isCatPresent ? "Yes" : "No");

    // 1. ส่งค่า Distance (ใช้เป็น foodLevel)
    if (Firebase.RTDB.setFloat(&fbdo, PATH_FOOD_DISTANCE, foodLevel)) {
        Serial.println(" - Distance sent success");
    } else {
        Serial.print(" - Distance failed: ");
        Serial.println(fbdo.errorReason());
    }

    // 2. ส่งค่า Status
    if (Firebase.RTDB.setBool(&fbdo, PATH_IS_CAT_PRESENT, isCatPresent)) {
        Serial.println(" - Status sent success");
    } else {
        Serial.print(" - CatPresent failed: ");
        Serial.println(fbdo.errorReason());
    }
    
    // 3. ส่งค่า Environmentals (รวม Tempe/Humidity/Ammonia/Turbidity)
    Firebase.RTDB.setFloat(&fbdo, PATH_AIR_TEMP, currentSensorData.airTemp);
    Firebase.RTDB.setFloat(&fbdo, PATH_HUMIDITY, currentSensorData.humidity);
    Firebase.RTDB.setFloat(&fbdo, PATH_AMMONIA, currentSensorData.ammoniaPPM);
    Firebase.RTDB.setFloat(&fbdo, PATH_TURBIDITY, currentSensorData.turbidityNTU);
    

    // 4. ตรวจสอบและส่งแจ้งเตือนอาหารต่ำ (ใช้ Distance เป็นตัวชี้วัด)
    checkLowFoodAlert(foodLevel); 

    // 5. ส่ง Timestamp
    Firebase.RTDB.setInt(&fbdo, PATH_LAST_UPDATE, Firebase.getCurrentTime());
    
    Serial.print("CurrentTime: "); Serial.println(Firebase.getCurrentTime());
    Serial.println("--------------------------------");
}

void checkLowFoodAlert(float currentDistance) {
    // ปรับตรรกะ: อาหารต่ำเมื่อ 'ระยะทาง' สูง (กล่องว่าง)
    if (currentDistance > LOW_FOOD_THRESHOLD && !lowFoodAlertSent) { 
        String msg = "🚨 ATTENTION: Food level is getting low! Distance (";
        msg += String(currentDistance, 2);
        msg += " cm) is high.";
        bot.sendMessage(CHAT_ID, msg, "");
        lowFoodAlertSent = true;
    } else if (currentDistance <= LOW_FOOD_THRESHOLD) {
        lowFoodAlertSent = false; 
    }
}

// ==========================================================
// SERIAL & TELEGRAM FUNCTIONS
// (UNCHANGED)
// ==========================================================

void processCommand(String command) { 
    command.trim(); 
    
    Serial.print("Serial Received: ");
    Serial.println(command);

    if (command == "status") {
        sendTelegramCommand("/status_report"); 
        return;
    }
    
    if (command.indexOf('=') > 0) {
        // ... (ถ้ามีข้อมูลอื่นที่ส่งผ่าน Serial)
    }
    
    String msg1 = "OK:";
    msg1 += command;
    anotherSerial.println(msg1);
}

void sendTelegramCommand(String command) {
    String msg2 = "Sending to Telegram: ";
    msg2 += command;
    Serial.println(msg2);

    if (command == "/status_report") {
        // อ่านข้อมูลทั้งหมดจาก struct ล่าสุดที่เก็บไว้ (ถูกอัพเดททุก 3 วินาที)
        
        String catPresence = currentSensorData.isCatPresent ? "Yes" : "No";

        String statusMsg = "--- 📦 Cat Box Status Report ---\n";
        statusMsg += "🍚 Food Distance: ";
        statusMsg += String(currentSensorData.foodDistanceCM, 2);
        statusMsg += " cm\n";
        statusMsg += "🐱 Cat Present: ";
        statusMsg += catPresence;  // Use the variable instead
        statusMsg += "\n🌡️ Air Temp: ";
        statusMsg += String(currentSensorData.airTemp, 1);
        statusMsg += " °C\n🧪 Ammonia: ";
        statusMsg += String(currentSensorData.ammoniaPPM, 2);
        statusMsg += " PPM\n💧 Turbidity: ";
        statusMsg += String(currentSensorData.turbidityNTU, 1);
        statusMsg += " NTU";
                            
        bot.sendMessage(CHAT_ID, statusMsg, "");
    }
    
    String msg1 = "OK:";
    msg1 += command;
    anotherSerial.println(msg1);
}