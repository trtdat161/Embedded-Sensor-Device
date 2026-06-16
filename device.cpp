#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>
#include <WiFiManager.h>

// ╔══════════════════════════════════════╗
// ║          CẤU HÌNH HỆ THỐNG           ║
// ╚══════════════════════════════════════╝

/* ------- MQTT public broker -------- */
const char* mqtt_broker = "broker.hivemq.com";
const int   mqtt_port   = 1883;

// khai báo LCD
LiquidCrystal_I2C lcd(0x27, 16, 4);

WiFiClient   wiFiClient;
PubSubClient mqttClient(wiFiClient);

// ─── Device ID riêng cho mỗi ESP (dùng MAC address, không bao giờ trùng) ───
String deviceId;          // sẽ gán giá trị trong setup(), sau khi WiFi connect
String mqtt_client_id;    // ID để connect MQTT, phải unique
String topic_command;     // topic riêng để NHẬN lệnh — VD: esp8266/AB:CD:EF/command
String topic_sensor;      // topic riêng để GỬI sensor data

// ─── State streaming sensor data ───
bool isStreaming = false;
unsigned long lastPublish = 0;
const unsigned long publishInterval = 2000; // 2 giây/lần

// ─────────────────────────────────────────
// setUpWifi — KHÔNG hardcode ssid/pass.
// Lần đầu: ESP phát AP "ESP8266_Setup", user vào 192.168.4.1 nhập WiFi nhà.
// Lần sau: tự connect bằng credentials đã lưu sẵn trong flash.
// ─────────────────────────────────────────
void setUpWifi(){
  WiFiManager wifiManager;

  lcd.setCursor(0, 0);
  lcd.print("WIFI SETUP MODE ");

  if(!wifiManager.autoConnect("ESP8266_Setup")){
    Serial.println("Connect WiFi failed, restart...");
    lcd.setCursor(0, 1);
    lcd.print("WIFI FAILED!    ");
    delay(3000);
    ESP.restart();
  }

  Serial.println("Connect WiFi OK");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  lcd.setCursor(0, 0);
  lcd.print("DTECH WELCOME :)");
  lcd.setCursor(0, 1);
  lcd.print("WIFI CONNECTED! ");
}

// ─────────────────────────────────────────
// Build deviceId + các topic riêng cho từng thiết bị.
// LÝ DO: nếu dùng topic cứng chung (VD "esp8266/command") thì khi có
// nhiều ESP của nhiều user khác nhau, lệnh gửi cho thiết bị A sẽ bị
// thiết bị B nhận luôn → loạn. Dùng MAC address làm ID vì mỗi ESP có
// 1 MAC duy nhất, không trùng nhau, không cần tự sinh random.
// ─────────────────────────────────────────
void setUpDeviceId(){
  deviceId       = WiFi.macAddress();           // VD: "24:6F:28:AB:CD:EF"
  mqtt_client_id = "ESP8266_" + deviceId;
  topic_command  = "esp8266/" + deviceId + "/command";
  topic_sensor   = "esp8266/" + deviceId + "/sensor";

  Serial.println("Device ID: " + deviceId);
  Serial.println("Topic command: " + topic_command);
  Serial.println("Topic sensor : " + topic_sensor);
}

// nhận lệnh từ MQTT (BE publish lệnh lên đúng topic_command của thiết bị này)
void callback(char* topic, byte* payload, unsigned int length){
  String command = "";
  for(int i = 0; i < length; i++){
    command += (char)payload[i];
  }

  Serial.println("--------------");
  Serial.print("Nhan: ");
  Serial.println(command);
  Serial.println("--------------");

  if(command == "connect"){
    Serial.println("-> Bat dau doc sensor + publish");
    isStreaming = true;
  }
  else if(command == "stop"){
    Serial.println("-> Stop publish");
    isStreaming = false;
  }
  else{
    Serial.println("Khong xac dinh: " + command);
  }
}

// kết nối MQTT — lặp lại tới khi connected, vì ESP cần MQTT để nhận lệnh
void reconnectMQTT(){
  while(!mqttClient.connected()){
    Serial.println("Connect MQTT ...");

    if(mqttClient.connect(mqtt_client_id.c_str())){
      Serial.println("Da ket noi MQTT");
      mqttClient.subscribe(topic_command.c_str()); // subscribe topic RIÊNG của thiết bị này
      Serial.println("Da subscribe: " + topic_command);

      lcd.setCursor(0, 1);
      lcd.print("STABLE DEVICE!  ");
    }
    else{
      Serial.print("Loi MQTT state: ");
      Serial.println(mqttClient.state());
      lcd.setCursor(0, 1);
      lcd.print("CANNOT CONNECT! ");
      delay(5000);
    }
  }
}

void disconnectMQTT(){
  mqttClient.disconnect();
  isStreaming = false; // ngắt MQTT thì dừng streaming luôn, tránh lỗi publish khi đã disconnect
  Serial.println("Da ngat ket noi MQTT");
  lcd.setCursor(0, 1);
  lcd.print("MQTT Stopped!   ");
}

// đọc sensor (demo data, thay bằng DHT thật khi gắn cảm biến) + publish JSON
void publishSensorData(){
  if(!mqttClient.connected()) return;

  // [TODO] thay bằng đọc DHT thật:
  // float temp = dht.readTemperature();
  // float humidity = dht.readHumidity();
  float temp     = 25.5;
  float humidity = 60.0;

  StaticJsonDocument<128> doc;
  doc["temperature"] = temp;
  doc["humidity"]    = humidity;
  doc["timestamp"]   = millis();

  char buffer[128];
  serializeJson(doc, buffer);

  mqttClient.publish(topic_sensor.c_str(), buffer); // publish lên topic RIÊNG của thiết bị này
  Serial.println("Published: " + String(buffer));
}

void setup(){
  Serial.begin(115200);
  delay(1000);

  Wire.begin(D2, D1); // I2C: SDA=D2, SCL=D1 trên NodeMCU
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("DTECH WELCOME :)");

  setUpWifi();       // 1. Connect WiFi trước (cần WiFi mới lấy được MAC + connect MQTT)
  setUpDeviceId();   // 2. Build deviceId + topic riêng SAU KHI có WiFi

  mqttClient.setServer(mqtt_broker, mqtt_port);
  mqttClient.setCallback(callback);
  reconnectMQTT();   // 3. Connect MQTT + subscribe topic riêng

  Serial.println("San sang!");
}

void loop(){
  ConnectDevice();

  // publish sensor data theo interval, dùng millis() để KHÔNG block bằng delay()
  if(isStreaming && millis() - lastPublish >= publishInterval){
    lastPublish = millis();
    publishSensorData();
  }
}

/* -------- giữ MQTT luôn connected + lắng nghe message đến -------- */
void ConnectDevice(){
  if(!mqttClient.connected()){
    reconnectMQTT();
  }
  mqttClient.loop(); // BẮT BUỘC có dòng này, không thì callback() không bao giờ được gọi
}