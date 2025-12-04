#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <SoftwareSerial.h>

//Pins constant
int TxPin = 22;
int RxPin = 23;

//Variables
char ssid[] = "azaza";
char password[] = "cmej3842";
String BOTtoken = "8535693734:AAHKYcNwIM7gJulTf1Xtp4dNxbBBCy8c2Bg"; 
String CHAT_ID = "-1003452411351";

SoftwareSerial anotherSerial(RxPin, TxPin);
WiFiClientSecure clientTCP;
UniversalTelegramBot bot(BOTtoken, clientTCP);

void processCommand(String);
void sendTelegramCommand(String command);

void setup() {
  Serial.begin(9600);
  anotherSerial.begin(19200);

  /*****************WI-FI*****************/
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting To WiFi Network .");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(100);
  }
  Serial.println("\nConnected To The WiFi Network");
  
  // ตั้งค่า Telegram
  clientTCP.setInsecure();
  
  // แจ้งเตือนว่าระบบพร้อม
  bot.sendMessage(CHAT_ID, "🟢 Serial to Telegram Bridge Online!", "");
}

void loop() {
  if (anotherSerial.available() > 0) {
    String sensorOutput = anotherSerial.readStringUntil('\n');
    processCommand(sensorOutput);
  }
  delay(10);
}

void processCommand(String command) { 
  command.trim(); 
  
  Serial.print("Received: ");
  Serial.println(command);

  if (command == "tp" || command == "check") {
    sendTelegramCommand("/check");
    return;
  }
  else if (command == "scan" || command == "ai") {
    sendTelegramCommand("/scan");
    return;
  }
  else if (command == "photo" || command == "pic") {
    sendTelegramCommand("/photo");
    return;
  }
  
  // ตรวจสอบคำสั่งแบบ sensor (d=1, t=26)
  if (command.indexOf('=') > 0) {
    char sensorId = command[0];
    float value = (command.substring(command.indexOf('=') + 1, command.length())).toFloat();
    
    Serial.print(sensorId);
    Serial.print('-');
    Serial.println(value);

    switch(sensorId) {
      case 'd':
        // ตัวอย่าง: ถ้า d=1 ให้ส่ง /check
        if (value == 1) {
          sendTelegramCommand("/check");
        }
        break;
    }
  }
}

void sendTelegramCommand(String command) {
  Serial.println("Sending to Telegram: " + command);

  bool sent = bot.sendMessage(CHAT_ID, command, "");
  
  if (sent) {
    Serial.println("✅ Command sent successfully");
  } else {
    Serial.println("❌ Failed to send command");
  }
  
  anotherSerial.println("OK:" + command);
}