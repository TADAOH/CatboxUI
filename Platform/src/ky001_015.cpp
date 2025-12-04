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
