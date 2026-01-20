
#include<Arduino.h>
#include<ESP32Servo.h>
#include<SPI.h>
#include<MFRC522.h>
#include<DHT.h>
#include<Wire.h>
#include<Adafruit_Sensor.h>
#include<ESPAsyncWebServer.h>
#include<WiFi.h>
#include<AsyncTCP.h>

const char *ssid = "Thu Huyền tí ton";
const char *password = "12345678";

#define servo_door_pin 22
#define servo_rain_pin 17
#define rain_pin 32
#define SS_PIN 5
#define RST_PIN 4
#define DHTPIN 27
#define DHTTYPE DHT11
AsyncWebServer server(80);
DHT dht(DHTPIN, DHTTYPE);

Servo servoRain;
Servo servoDoor;


MFRC522 mfrc522(SS_PIN, RST_PIN);
unsigned long doorOpenTime = 0;
bool doorIsOpen = false;
int doorOpen = 3000;

void moveServoRain(bool x);
void moveServoDoor();
String readDHTtemp();
String readDHThum();
String processor(const String& var);
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>SmartHome</title>
  <style>
    body { 
      font-family: Arial, Helvetica, sans-serif; 
      text-align: center; 
      background: #f4f6f9; 
      margin: 0; 
      padding: 0;
    }
    h2 { 
      font-size: 2rem; 
      color: #2c3e50; 
      margin: 20px 0;
    }
    .card {
      display: inline-block;
      background: #fff;
      padding: 20px;
      margin: 15px;
      border-radius: 12px;
      box-shadow: 0 4px 12px rgba(0,0,0,0.15);
      min-width: 160px;
    }
    .label {
      font-size: 1.1rem; 
      color: #555;
    }
    .value {
      font-size: 2rem; 
      font-weight: bold; 
      color: #0077cc;
      margin-top: 10px;
      display: block;
    }
  </style>
</head>
<body>
  <h2>SmartHome</h2>
  <div class="card">
    <div class="label">🌡️ Nhiệt độ</div>
    <span class="value" id="temperature">%TEMPERATURE%</span> °C
  </div>
  <div class="card">
    <div class="label">💧 Độ ẩm</div>
    <span class="value" id="humidity">%HUMIDITY%</span> %
  </div>
</body>
<script>
setInterval(function(){
  fetch("/temperature")
    .then(r => r.text())
    .then(t => document.getElementById("temperature").innerHTML = t);
}, 5000);

setInterval(function(){
  fetch("/humidity")
    .then(r => r.text())
    .then(t => document.getElementById("humidity").innerHTML = t);
}, 5000);
</script>
</html>
)rawliteral";



void setup() {
  Serial.begin(115200); 
  pinMode(rain_pin, INPUT);
  servoRain.attach(servo_rain_pin);
  servoRain.write(90);
  servoDoor.attach(servo_door_pin);
  servoDoor.write(0);
  SPI.begin();
  mfrc522.PCD_Init();
  dht.begin();
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(1000);
    Serial.println("Connecting to WiFi..");
  }

  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html, processor);
  });

  server.on("/temperature", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", readDHTtemp());
  });

  server.on("/humidity", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", readDHThum());
  });
  server.begin();
}

void loop() {
  // 
  bool raining = (digitalRead(rain_pin) == LOW);
  moveServoRain(raining);

  // 
  moveServoDoor();

  // Kiểm tra thời gian mở cửa
  if(doorIsOpen && (millis() - doorOpenTime>= doorOpen)){
    servoDoor.write(0);  
    doorIsOpen = false;
  }
}

void moveServoRain(bool raining){
  if(raining){
    servoRain.write(0);
  } else{
    servoRain.write(90);
  }
}

void moveServoDoor(){
  if(mfrc522.PICC_IsNewCardPresent()) {
      Serial.println("---");
      if(mfrc522.PICC_ReadCardSerial()) {
          String uidStr = "";
          for(byte i=0; i < mfrc522.uid.size; i++){
              if(mfrc522.uid.uidByte[i] < 0x10) uidStr += "0";
              uidStr += String(mfrc522.uid.uidByte[i], HEX);
          }
          uidStr.toUpperCase();
          Serial.print("Card UID: ");
          Serial.println(uidStr);

          // UID cố định: 82 7E BA 02
          if(uidStr == "827EBA02" && !doorIsOpen){
              servoDoor.write(90);         
              doorOpenTime = millis();     
              doorIsOpen = true;
          } else {
              Serial.println("sai the");
          }
          mfrc522.PICC_HaltA();
          mfrc522.PCD_StopCrypto1();
      }
  }
}
String readDHTtemp(){
  float temp = dht.readTemperature();
  if(isnan(temp)){
    return "---";
  }else{
    return String(temp);
  }
} 
String readDHThum(){
  float hum = dht.readHumidity();
  if(isnan(hum)){
    return "---";
  }else{
    return String(hum);
  }
} 
String processor(const String& var){
  if (var == "TEMPERATURE") {
    return readDHTtemp();
  }
  else if (var == "HUMIDITY") {
    return readDHThum();
  }
  return String();
}
