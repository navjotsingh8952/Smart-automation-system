#define PIR_SENSOR 4
#define SHUTTER1 12
#define SHUTTER2 13
#define BUZZER 15
#define LIGHT_SENSOR 18
#define WATER_PUMP 19
#define RAIN_SENSOR 23
#define FIRE_SENSOR 26
#define LIGHT 27
#define DHT_SENSOR 33
#define MOISTURE_SENSOR 34
#define DEBUG true
#define MSSID "ADMIN12345"
#define MPASS "ADMIN12345"
#define API_KEY "YIQXUAUV6CP1CS7P"
#include <DHT.h>
#include <Wire.h>
#include <BH1750.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <HTTPClient.h>
const String MOBILE_NO = "+917696770770";

HTTPClient http;
WiFiClient wifiClient;
BH1750 lightMeter;
DHT dht(DHT_SENSOR, DHT11);
void setup() {
  Serial.begin(9600);
  dht.begin();
  Wire.begin();
  lightMeter.begin();
  pinMode(PIR_SENSOR, INPUT);
  pinMode(RAIN_SENSOR, INPUT);
  pinMode(MOISTURE_SENSOR, INPUT);
  pinMode(FIRE_SENSOR, INPUT);
  pinMode(WATER_PUMP, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(LIGHT, OUTPUT);
  pinMode(SHUTTER1, OUTPUT);
  pinMode(SHUTTER2, OUTPUT);


  digitalWrite(WATER_PUMP, LOW);
  digitalWrite(LIGHT, LOW);
  digitalWrite(BUZZER, LOW);
  digitalWrite(SHUTTER1, LOW);
  digitalWrite(SHUTTER2, LOW);

  initWiFi();
  beep();
  delay(1500);
}

float humidityVal, tempVal, lightVal;
int motionVal, rainVal, fireVal, moistureVal;
bool lightStatus = false, pumpStatus = false, shutterStatus = false;
void loop() {
  getValuesFromSensor();
  if (fireVal) {
    beep();
    sendMessage(String("Fire Detected"), MOBILE_NO);
  }
  if (lightVal < 100) {
    if (!lightStatus) {
      digitalWrite(LIGHT, HIGH);
      beep();
      lightStatus = true;
    }
  } else {
    lightStatus = false;
    digitalWrite(LIGHT, LOW);
  }

  if (!moistureVal) {
    if (!pumpStatus) {
      digitalWrite(WATER_PUMP, HIGH);
      beep();
      pumpStatus = true;
    }
  } else {
    pumpStatus = false;
    digitalWrite(WATER_PUMP, LOW);
  }
  if (rainVal) {
    shutter("open");
  } else {
    shutter("close");
  }

  sendDataToServer();
  delay(3000);
}
void shutter(String status) {
  if (status == "open") {
    if (!shutterStatus) {
      beep();
      digitalWrite(SHUTTER1, LOW);
      digitalWrite(SHUTTER2, HIGH);
      delay(1000);
      digitalWrite(SHUTTER1, LOW);
      digitalWrite(SHUTTER2, LOW);
      shutterStatus = true;
    }
  } else {
    if (shutterStatus) {
      beep();
      shutterStatus = false;
      digitalWrite(SHUTTER1, HIGH);
      digitalWrite(SHUTTER2, LOW);
      delay(1000);
      digitalWrite(SHUTTER1, LOW);
      digitalWrite(SHUTTER2, LOW);
    }
  }
}
void getValuesFromSensor() {
  humidityVal = dht.readHumidity();
  tempVal = dht.readTemperature();
  moistureVal = !digitalRead(MOISTURE_SENSOR);
  motionVal = digitalRead(PIR_SENSOR);
  rainVal = !digitalRead(RAIN_SENSOR);
  fireVal = !digitalRead(FIRE_SENSOR);
  lightVal = lightMeter.readLightLevel();
  Serial.print("Humidity: ");
  Serial.print(humidityVal);
  Serial.println(" %");
  Serial.print("Temperature: ");
  Serial.print(tempVal);
  Serial.println(" °C");
  Serial.print("Moisture: ");
  Serial.println(moistureVal);
  Serial.print("Fire: ");
  Serial.println(fireVal);
  Serial.print("Rain: ");
  Serial.println(rainVal);
  Serial.print("Motion: ");
  Serial.println(motionVal);
  Serial.print("Light: ");
  Serial.print(lightVal);
  Serial.println(" lx");
  Serial.println("-------------------------------");
}
void sendMessage(String msg, String mobileNo) {
  Serial2.begin(115200);                              //Begin serial communication with Arduino and SIM800L
  Serial2.println("AT+CMGF=1");                       //Sets the GSM Module in Text Mode
  delay(1000);                                        // Delay of 1000 milli seconds or 1 second
  Serial2.println("AT+CMGS=\"" + mobileNo + "\"\r");  // Replace x with mobile number
  delay(1000);
  Serial2.println(msg);  // The SMS text you want to send
  delay(100);
  Serial2.println((char)26);  // ASCII code of CTRL+Z
  delay(1000);
  Serial2.end();
  if (DEBUG) {
    Serial.println(msg);
    Serial.println("Message Sent");
  }
}

void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(MSSID, MPASS);
  unsigned long s_time = millis();
  Serial.println("Connecting to WiFi ..");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print('.');
    if (millis() - s_time > 5000)
      break;
    delay(500);
  }
  Serial.print("WiFi Connected ");
  Serial.println(WiFi.localIP());
}

void sendDataToServer() {
  if (WiFi.status() == WL_CONNECTED) {
    String url = "http://api.thingspeak.com/update?api_key=" + String(API_KEY) + "&field1=" + String(tempVal) + "&field2=" + String(humidityVal) + "&field3=" + String(motionVal) + "&field4=" + String(rainVal) + "&field5=" + String(lightVal) + "&field6=" + String(fireVal) + "&field7=" + String(moistureVal);
    http.begin(wifiClient, url);
    int code = http.GET();
    if (code == 200) {
      String payload = http.getString();
      Serial.println(payload);
      http.end();
    } else {
      Serial.println(code);
    }
    http.end();
  } else {
    initWiFi();
  }
}
void beep() {
  digitalWrite(BUZZER, HIGH);
  delay(100);
  digitalWrite(BUZZER, LOW);
  delay(100);
}
