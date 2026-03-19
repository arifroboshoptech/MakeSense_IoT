/**
 * Version 1.0.0
 * MakeSense IoT - ESP32 MQTT Gas Sensor
 *
 * Reads an analog gas sensor (MQ-series) and publishes the value
 * to an MQTT broker as JSON. WiFi is configured via WiFiManager
 * captive portal triggered by a button press.
 *
 * Red/green LEDs provide a local threshold-based alert.
 *
 * MQTT Topics:
 *   Publish:   {prefix}/data    — Gas sensor value (JSON)
 *   Subscribe: {prefix}/control — Remote commands
 *
 * Hardware: ESP32 + MQ-series analog gas sensor + red/green LEDs
 *
 * Pin Mapping:
 *   GPIO32 — Analog gas sensor input
 *   GPIO23 — Red LED (alert)
 *   GPIO22 — Green LED (normal)
 *   GPIO16 — WiFi config trigger button
 *
 * Copyright (c) 2026 Roboshop Technologies Sdn Bhd. All rights reserved.
 */

#include <Wire.h>
#include <WiFi.h>
#include <MQTT.h>
#include <WiFiManager.h>


#define WIFI_SSID             "makesense_roboshop" //change to your personal Access Point
#define WIFI_PASSWORD         "your_wifi_password" 
#define MQTT_HOST             "broker.hivemq.com"
#define MQTT_PREFIX_TOPIC     "iotkit2010335954/mqtt" //change to your own mqtt prefix
#define MQTT_PUBLISH_TOPIC    "/data"
#define MQTT_SUBSCRIBE_TOPIC  "/control"

#define TRIGGER_PIN 16
#define GAS_PIN 32
#define LED_RED 23
#define LED_GREEN 22

#define treshold 500




int timeout = 120;






WiFiClient net;
MQTTClient mqtt(1024);

String wifi_status;

unsigned long lastMillis = 0;

void connectToWiFi() {
  Serial.print("Connecting to Wi-Fi");
 

  WiFi.mode(WIFI_STA);
  //WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  WiFiManager wm; 
  wm.setConfigPortalTimeout(timeout); 

  if (!wm.startConfigPortal(WIFI_SSID)) {
      Serial.println("failed to connect and hit timeout");
      delay(3000);
      //reset and try again, or maybe put it to deep sleep
      ESP.restart();
      delay(5000);
    }

    //if you get here you have connected to the WiFi
    Serial.println("connected");
    wifi_status = "ON ";
}

void messageReceived(String &topic, String &payload) {
  Serial.println("Incoming Status: " + payload);
  Serial.println();


}

void connectToMqttBroker(){
  Serial.print("Connecting to '" + String(MQTT_HOST) + "' ...");
  
  mqtt.begin(MQTT_HOST, net);
  mqtt.onMessage(messageReceived);
  

  String uniqueString = String(WIFI_SSID) + "-" + String(random(1, 98)) + String(random(99, 999));
  char uniqueClientID[uniqueString.length() + 1];
  
  uniqueString.toCharArray(uniqueClientID, uniqueString.length() + 1);
  
  while (!mqtt.connect(uniqueClientID)) {
    Serial.print(".");
    delay(500);
  }

  Serial.println(" connected!");

  Serial.println("Subscribe to: " + String(MQTT_PREFIX_TOPIC) + String(MQTT_SUBSCRIBE_TOPIC));
  
  mqtt.subscribe(String(MQTT_PREFIX_TOPIC) + String(MQTT_SUBSCRIBE_TOPIC));

}


void setup() {
  
  Serial.begin(115200);
  pinMode(TRIGGER_PIN, INPUT_PULLUP);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  delay(2000);

  Serial.println("\nESP32 MQTT");
  //connectToWiFi();
  //connectToMqttBroker();

  Serial.println();

}

void loop() { 
 
  mqtt.loop();
  delay(10);  // <- fixes some issues with WiFi stability


  //Online Mode Triggered
  if (digitalRead(TRIGGER_PIN) == HIGH){
    Serial.println("Button Triggered");
 

    connectToWiFi();
    connectToMqttBroker();

    if (!mqtt.connected()) {
      connectToMqttBroker();
    }
     
  }

  if (WiFi.status() != WL_CONNECTED){
      wifi_status = "OFF";
    }  

    //gas value
    int gas_value= analogRead(GAS_PIN);
    //gas_value = map(gas_value,550,0,0,100);
    Serial.print("Gas Value : ");
    Serial.print(gas_value);
    
    

    //led trigger

    if (gas_value < 500) {
      digitalWrite(LED_RED,HIGH);
      digitalWrite(LED_GREEN,LOW);    
  }
  else
    {
      digitalWrite(LED_RED,LOW);
      digitalWrite(LED_GREEN,HIGH);     
    }


    

    

    //send via mqtt

    if (millis() - lastMillis > 10000) {
    lastMillis = millis();

    String dataInJson = "{";
    dataInJson += "\"gasvalue\":" + String(gas_value);
    dataInJson += "}";

    Serial.println("Data to Publish: " + dataInJson);
    Serial.println("Length of Data: " + String(dataInJson.length()));
    Serial.println("Publish to: " + String(MQTT_PREFIX_TOPIC) + String(MQTT_PUBLISH_TOPIC));
    
    mqtt.publish(String(MQTT_PREFIX_TOPIC) + String(MQTT_PUBLISH_TOPIC), dataInJson);
  }
  
  Serial.println();

  delay(2000);   

  

}
