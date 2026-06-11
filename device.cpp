#include <ESP8266WiFi.h>
  #include <PubSubClient.h>
  #include <DHT.h>
  #include <Wire.h>
  #include <LiquidCrystal_I2C.h>
  #include <ArduinoJson.h>

  // ╔══════════════════════════════════════╗
  // ║          CẤU HÌNH HỆ THỐNG           ║
  // ╚══════════════════════════════════════╝


  const char* ssid = "Tien Dat";
  const char* password = "...";

  /* ------- MQTT public broker -------- */
  const char* mqtt_broker = "broker.hivemq.com";
  const int mqtt_port = 1883;
  const char* mqtt_client_id = "ESP8266_Device";
  const char* topic_command = "esp8266/command";

  // khai báo LCD
  LiquidCrystal_I2C lcd(0x27, 16, 4);

  WiFiClient wiFiClient;
  PubSubClient mqttClient(wiFiClient);

  void setUpWifi(){
    Serial.println("connect wifi");
    WiFi.begin(ssid, password);

    // nếu wifi chưa connect thì ...
    while(WiFi.status() != WL_CONNECTED){
      delay(500);
      Serial.print("...");
    }

    Serial.println("connect wifi OKE");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  }

  // nhận lệnh từ MQTT
  void callback(char* topic, byte* payload, unsigned int length){
    String command = "";
    for(int i = 0; i < length; i++){
      command += (char)payload[i];
    }

    Serial.println("--------------");
    Serial.print("Nhận");
    Serial.println(command);
    Serial.println("--------------");

    /* ========> GỌI HÀM THỰC HIỆN HÀNH ĐỘNG ... <======== */
    if(command == "stop"){
      Serial.println("-> Stop");
      // gọi hàm dừng kết nối
    }else{
      Serial.println("không xác định: " + command);
    }
  }

  // kết nối mqtt đây là hàm kết nối chính đến mqtt broker
  void reconnectMQTT(){
      while(!mqttClient.connected()){
        Serial.println("Connect MQTT ...");

        if(mqttClient.connect(mqtt_client_id)){
          Serial.println("Đã kết nối MQTT");
          mqttClient.subscribe(topic_command);
          Serial.println("đã subscribe");

          /* LCD in ra text */
          lcd.setCursor(0, 1);// hàng 2 (hàng 1 đang hiện "DTECH WELCOME YOU"
          lcd.print("MQTT Connected! ");

        }else{
          Serial.print("Lỗi: ");
          Serial.println(mqttClient.state());
          delay(5000);
        }
      }
  }

  // disconnectMQTT
  void disconnectMQTT(){
    mqttClient.disconnect();
    Serial.println("Đã ngắt kết nối MQTT");
    // CLD
    lcd.setCursor(0, 1);
    lcd.print("MQTT Stopped!");  // dấu cách cuối để xóa chữ cũ
  }

  void setup(){
    Serial.begin(57600);
    delay(1000);

    /*  khai báo cấu hình... */
    // khởi tạo I2C (SDA=D2, SCL=D1 trên NodeMCU)
    Wire.begin(D2, D1);
    // khởi tạo lcd
    lcd.init();

    // bật đèn nền
    lcd.backlight();

    // in chữ lên màn hình
// setCursor(cột, hàng) — đều bắt đầu từ 0
    lcd.setCursor(0, 0);// hàng 1, cột 1
    lcd.print("DTECH WELCOME YOU");
    /* khai báo cấu hình... */ 

    setUpWifi();
    mqttClient.setServer(mqtt_broker, mqtt_port);
    mqttClient.setCallback(callback);
    Serial.print("Sẵn sàng!");
  }

  void loop() {
  // esp luôn giữ connect broker
  if(!mqttClient.connected()){
    reconnectMQTT();
  }
  mqttClient.loop();
  }