#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h> 
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h> 
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "time.h"
#include "config_secrets.h"

// --- เพิ่ม Firebase ---
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>

WiFiClientSecure clientTCP;
UniversalTelegramBot bot(BOT_TOKEN, clientTCP);

// Firebase Objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
bool signupOK = false;

const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 7 * 3600; 
const int   daylightOffset_sec = 0;

// Pin กล้อง AI Thinker
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#define LED_GPIO_NUM       4 

// ตัวแปรควบคุมการ Trigger จาก Main
unsigned long lastTriggerCheck = 0;

// ===========================
// 2. Helper Functions
// ===========================
String sendPhotoByBuffer(camera_fb_t * fb) {
  WiFiClientSecure client_post;
  client_post.setInsecure(); 

  if (client_post.connect("api.telegram.org", 443)) {
    Serial.println("Sending photo to Telegram...");
    String boundary = "------------------------b8f610217e83e29b";
    String head = "--" + boundary + "\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n" + CHAT_ID + "\r\n--";
    head += boundary + "\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"esp32-cam.jpg\"\r\nContent-Type: image/jpeg\r\n\r\n";
    String tail = "\r\n--" + boundary + "--\r\n";
    uint32_t totalLen = fb->len + head.length() + tail.length();

    client_post.println("POST /bot" + String(BOT_TOKEN) + "/sendPhoto HTTP/1.1");
    client_post.println("Host: api.telegram.org");
    client_post.println("Content-Length: " + String(totalLen));
    client_post.println("Content-Type: multipart/form-data; boundary=" + boundary);
    client_post.println();
    client_post.print(head);

    uint8_t *fbBuf = fb->buf;
    size_t fbLen = fb->len;
    size_t chunkSize = 1024;
    for (size_t n = 0; n < fbLen; n += chunkSize) {
      if (n + chunkSize < fbLen) client_post.write(fbBuf, chunkSize);
      else client_post.write(fbBuf, fbLen % chunkSize);
      fbBuf += chunkSize;
    }
    client_post.print(tail);
    client_post.stop();
    return "OK";
  } else {
    return "Connection Failed";
  }
}

// ===========================
// 3. AI Analysis Functions
// ===========================
bool isCat(String label) {
  label.toLowerCase();
  if (label.indexOf("cat") != -1) return true;
  if (label.indexOf("tabby") != -1) return true;
  if (label.indexOf("tiger") != -1) return true;
  if (label.indexOf("siamese") != -1) return true;
  if (label.indexOf("kitten") != -1) return true;
  if (label.indexOf("egyptian") != -1) return true; 
  if (label.indexOf("lynx") != -1) return true;
  return false;
}

bool isDog(String label) {
  label.toLowerCase();
  if (label.indexOf("dog") != -1) return true;
  if (label.indexOf("puppy") != -1) return true;
  if (label.indexOf("terrier") != -1) return true;
  if (label.indexOf("retriever") != -1) return true;
  if (label.indexOf("beagle") != -1) return true;
  if (label.indexOf("shepherd") != -1) return true;
  if (label.indexOf("husky") != -1) return true;
  if (label.indexOf("bull") != -1) return true;
  if (label.indexOf("boxer") != -1) return true;
  if (label.indexOf("poodle") != -1) return true;
  if (label.indexOf("corgi") != -1) return true;
  if (label.indexOf("chihuahua") != -1) return true;
  if (label.indexOf("pug") != -1) return true;
  if (label.indexOf("spaniel") != -1) return true;
  return false;
}

// Function นี้คืนค่า Result String สำหรับ Telegram และอัพเดต Firebase ด้วย
String analyzeImage(camera_fb_t * fb) {
  HTTPClient http;
  String url = "https://router.huggingface.co/hf-inference/models/" + String(HF_MODEL);
  
  Serial.println("AI Analysis: Connecting to " + url);
  
  WiFiClientSecure client_hf;
  client_hf.setInsecure(); 
  client_hf.setTimeout(30000); 

  if (!http.begin(client_hf, url)) {
    return "❌ Connection Setup Failed";
  }

  http.addHeader("Authorization", "Bearer " + String(HF_TOKEN));
  http.addHeader("Content-Type", "image/jpeg");

  int httpResponseCode = http.POST(fb->buf, fb->len);
  String result = "";
  bool aiFoundCat = false; // ตัวแปรเก็บสถานะว่าเจอแมวไหม

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println("HF Code: " + String(httpResponseCode));
    
    if (response.indexOf("loading") != -1) {
      result = "⏳ Model is loading... Wait 30s & try again.";
    } 
    else if (httpResponseCode == 200) {
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, response);

      if (error) {
        result = "❌ JSON Error: " + String(error.f_str());
      } else if (doc.is<JsonArray>()) {
        result = "👁️ **Analysis Result:**\n";
        JsonArray array = doc.as<JsonArray>();
        
        bool foundCat = false;
        bool foundDog = false;
        String topLabel = "";
        
        for(JsonVariant v : array) {
          String label = v["label"].as<String>();
          float score = v["score"].as<float>();
          
          if (topLabel == "") topLabel = label + " (" + String(score * 100, 1) + "%)";

          if (isCat(label)) {
             foundCat = true;
             result += "🐱 **Cat detected!** (" + label + ")\n";
          } else if (isDog(label)) {
             foundDog = true;
             result += "🐶 **Dog detected!** (" + label + ")\n";
          } else {
             if (score > 0.2) {
                result += "• " + label + " (" + String(score * 100, 1) + "%)\n";
             }
          }
        }
        
        aiFoundCat = foundCat; // เก็บค่าสถานะ

        if (foundCat && foundDog) {
          result += "\n⚠️ Found BOTH Cat & Dog!";
        } else if (foundCat) {
          result += "\n✅ IT IS A CAT! 🐈";
        } else if (foundDog) {
          result += "\n✅ IT IS A DOG! 🐕";
        } else {
          result += "\n❌ Not sure (Mostly: " + topLabel + ")";
        }
        
      } else {
        result = "⚠️ Unknown Response";
      }
    } 
    else {
      result = ("❌ API Error (") + String(httpResponseCode) + ")"; 
    }
  } else {
    result = "❌ Connection Error";
  }

  http.end();

  // --- UPDATE FIREBASE HERE ---
  if (Firebase.ready() && signupOK) {
    Serial.print("Updating /cam_cat to: ");
    Serial.println(aiFoundCat);
    Firebase.RTDB.setBool(&fbdo, "/cam_cat", aiFoundCat);
  }

  return result;
}

// ===========================
// 4. Command Handlers
// ===========================

void handlePhotoCommand() {
  camera_fb_t * fb = esp_camera_fb_get();
  esp_camera_fb_return(fb); 
  delay(200);
  
  fb = esp_camera_fb_get();
  if(!fb) {
    bot.sendMessage(CHAT_ID, "Camera Capture Failed", "");
    return;
  }
  sendPhotoByBuffer(fb);
  esp_camera_fb_return(fb); 
}

void handleScanCommand() {
  camera_fb_t * fb = esp_camera_fb_get();
  esp_camera_fb_return(fb); 
  delay(200);

  fb = esp_camera_fb_get();
  if(!fb) {
    bot.sendMessage(CHAT_ID, "Camera Capture Failed", "");
    return;
  }
  
  bot.sendMessage(CHAT_ID, "Analyzing... 🧠", "");
  String result = analyzeImage(fb);
  bot.sendMessage(CHAT_ID, result, "");
  
  esp_camera_fb_return(fb); 
}

// 🟢 ฟังก์ชันหลัก: ถ่ายภาพ + AI + อัพเดต Firebase
void handleCheckCommand() {
  // 1. Clear Buffer
  camera_fb_t * fb = esp_camera_fb_get();
  esp_camera_fb_return(fb); 
  delay(200); 

  // 2. Capture Real Image
  fb = esp_camera_fb_get();
  if(!fb) {
    bot.sendMessage(CHAT_ID, "Camera Capture Failed", "");
    return;
  }
  
  // 3. ส่ง AI วิเคราะห์ (ภายในฟังก์ชันนี้จะอัพเดต /cam_cat ลง Firebase ด้วย)
  bot.sendMessage(CHAT_ID, "Checking... 🧐", "");
  String result = analyzeImage(fb);
  bot.sendMessage(CHAT_ID, result, "");
  
  // 4. ส่งรูปภาพ
  bot.sendMessage(CHAT_ID, "📸 Sending proof:", "");
  sendPhotoByBuffer(fb);
  
  // 5. คืนหน่วยความจำ
  esp_camera_fb_return(fb);
}


void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String text = bot.messages[i].text;
    String chat_id = String(bot.messages[i].chat_id);
    if (chat_id != CHAT_ID) continue;

    if (text == "/photo") { 
      bot.sendMessage(CHAT_ID, "Taking photo...", ""); 
      handlePhotoCommand(); 
    } 
    else if (text == "/scan") { 
      handleScanCommand(); 
    }
    else if (text == "/check") { 
      handleCheckCommand();
    }
    else if (text == "/start") { 
      bot.sendMessage(CHAT_ID, "Ready!\n/photo\n/scan\n/check", ""); 
    }
  }
}

// ===========================
// 5. SETUP
// ===========================
void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  Serial.begin(115200);

  camera_config_t configCam;
  configCam.ledc_channel = LEDC_CHANNEL_0;
  configCam.ledc_timer = LEDC_TIMER_0;
  configCam.pin_d0 = Y2_GPIO_NUM;
  configCam.pin_d1 = Y3_GPIO_NUM;
  configCam.pin_d2 = Y4_GPIO_NUM;
  configCam.pin_d3 = Y5_GPIO_NUM;
  configCam.pin_d4 = Y6_GPIO_NUM;
  configCam.pin_d5 = Y7_GPIO_NUM;
  configCam.pin_d6 = Y8_GPIO_NUM;
  configCam.pin_d7 = Y9_GPIO_NUM;
  configCam.pin_xclk = XCLK_GPIO_NUM;
  configCam.pin_pclk = PCLK_GPIO_NUM;
  configCam.pin_vsync = VSYNC_GPIO_NUM;
  configCam.pin_href = HREF_GPIO_NUM;
  configCam.pin_sccb_sda = SIOD_GPIO_NUM;
  configCam.pin_sccb_scl = SIOC_GPIO_NUM;
  configCam.pin_pwdn = PWDN_GPIO_NUM;
  configCam.pin_reset = RESET_GPIO_NUM;
  configCam.xclk_freq_hz = 20000000;
  configCam.pixel_format = PIXFORMAT_JPEG;

  if(psramFound()){
    configCam.frame_size = FRAMESIZE_VGA; 
    configCam.jpeg_quality = 10;           
    configCam.fb_count = 1; 
  } else {
    configCam.frame_size = FRAMESIZE_QVGA;
    configCam.jpeg_quality = 12;
    configCam.fb_count = 1;
  }
  
  esp_camera_init(&configCam);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  clientTCP.setInsecure();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected");
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // --- FIREBASE INIT ---
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase Connected");
    signupOK = true;
    Firebase.begin(&config, &auth);
  }

  bot.sendMessage(CHAT_ID, "Cat & Dog Detector (CAM) Online!\nWaiting for commands...", "");
}

void loop() {
  // 1. ตรวจสอบข้อความจาก Telegram ปกติ
  int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  while (numNewMessages) {
    handleNewMessages(numNewMessages);
    numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  }

  // 2. ตรวจสอบ Trigger จาก Firebase (สั่งโดย Main.cpp)
  // เช็คทุก 2 วินาที เพื่อไม่ให้เน็ตหน่วงเกินไป
  if (Firebase.ready() && signupOK && (millis() - lastTriggerCheck > 2000)) {
    lastTriggerCheck = millis();
    bool trigger = false;
    if (Firebase.RTDB.getBool(&fbdo, "/trigger_cam", &trigger)) {
      if (trigger) {
        Serial.println("🔥 Trigger Received from Main ESP!");
        // Reset Trigger ทันที
        Firebase.RTDB.setBool(&fbdo, "/trigger_cam", false);
        // รันคำสั่งตรวจสอบ
        handleCheckCommand();
      }
    }
  }

  delay(500); 
}
