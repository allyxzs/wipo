#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include "web_assets.h"

#if WIPO_MATRIX
void maxWrite(uint8_t registerAddress,uint8_t value) {
  digitalWrite(WIPO_MATRIX_CS,LOW);
  shiftOut(WIPO_MATRIX_DIN,WIPO_MATRIX_CLK,MSBFIRST,registerAddress);
  shiftOut(WIPO_MATRIX_DIN,WIPO_MATRIX_CLK,MSBFIRST,value);
  digitalWrite(WIPO_MATRIX_CS,HIGH);
}
#else
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C display(WIPO_LCD_ADDRESS, 16, 2);
#endif

WebServer server(80);
WiFiClient network;
PubSubClient mqtt(network);
String currentText = "WIPO READY";
String currentPixels;
bool pixelMode = false;
bool stationConnected = false;
unsigned long lastMqttAttempt = 0;
unsigned long lastFrame = 0;
uint16_t scrollOffset = 0;

// Five vertical columns, seven active rows per glyph. Unsupported symbols become spaces.
#if WIPO_MATRIX
const uint8_t font5x7[36][5] PROGMEM = {
  {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},
  {0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},
  {0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},
  {0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},
  {0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},
  {0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
  {0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},
  {0x3E,0x41,0x41,0x41,0x3E},{0x7F,0x09,0x09,0x09,0x06},
  {0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},
  {0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},
  {0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},
  {0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},
  {0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},
  {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},
  {0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
  {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},
  {0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
  {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E}
};
int glyphIndex(char c) { if(c >= 'A' && c <= 'Z') return c-'A'; if(c >= '0' && c <= '9') return c-'0'+26; return -1; }
void renderMatrix() {
  for(int y=0;y<8;y++) {
    uint8_t bits=0;
    for(int x=0;x<8;x++) {
      bool lit=false;
      if(pixelMode) lit=currentPixels[y*8+x]=='1';
      else {
        int source=x+scrollOffset-8;
        if(source>=0 && source/6 < (int)currentText.length() && source%6<5) {
          int index=glyphIndex(toupper((unsigned char)currentText[source/6]));
          if(index>=0) lit=pgm_read_byte(&font5x7[index][source%6]) & (1<<y);
        }
      }
      if(lit) bits|=(1<<(7-x));
    }
    maxWrite(y+1,bits);
  }
}
#else
void renderLcd() {
  display.clear();display.setCursor(0,0);display.print(currentText.substring(0,16));
  display.setCursor(0,1);display.print(currentText.substring(16,32));
}
#endif

void publishState();
void showText(const String& text) {
  currentText=text;pixelMode=false;scrollOffset=0;
#if WIPO_MATRIX
  renderMatrix();
#else
  renderLcd();
#endif
  publishState();
}
void showPixels(const String& pixels) {
  currentPixels=pixels;pixelMode=true;
#if WIPO_MATRIX
  renderMatrix();
#endif
  publishState();
}
bool validPixels(const String& value) {
  if(value.length()!=64)return false;
  for(size_t i=0;i<64;i++)if(value[i]!='0' && value[i]!='1')return false;
  return true;
}
String stateJson() {
  JsonDocument doc;
  doc["display"]=WIPO_MATRIX ? "matrix" : "lcd";
  doc["kind"]=pixelMode ? "pixels" : "text";
  doc["text"]=currentText;
  doc["pixels"]=currentPixels;
  doc["online"]=stationConnected;
  doc["ip"]=stationConnected ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  String output;serializeJson(doc,output);return output;
}
void publishState() {
  if(mqtt.connected())mqtt.publish((String(WIPO_MQTT_PREFIX)+"/state").c_str(),stateJson().c_str(),true);
}
void jsonError(int code,const char* reason) {
  JsonDocument doc;doc["error"]=reason;String output;serializeJson(doc,output);
  server.send(code,"application/json; charset=utf-8",output);
}
bool readJson(JsonDocument& doc) {
  if(server.header("Content-Type").indexOf("application/json")<0) {jsonError(415,"Use application/json.");return false;}
  String body=server.arg("plain");
  if(body.length()>512 || deserializeJson(doc,body)) {jsonError(400,"JSON invalido ou grande demais.");return false;}
  return true;
}
void handleMessage() {
  JsonDocument doc;if(!readJson(doc))return;
  if(!doc["text"].is<const char*>()) {jsonError(400,"Informe text.");return;}
  String text=doc["text"].as<String>();
  if(!text.length() || text.length()>120) {jsonError(400,"A mensagem deve ter 1 a 120 bytes.");return;}
  showText(text);server.send(200,"application/json",stateJson());
}
void handlePixels() {
#if !WIPO_MATRIX
  jsonError(409,"Pixel art requer a matriz 8x8.");return;
#endif
  JsonDocument doc;if(!readJson(doc))return;
  if(!doc["pixels"].is<const char*>()) {jsonError(400,"Informe pixels.");return;}
  String pixels=doc["pixels"].as<String>();
  if(!validPixels(pixels)) {jsonError(400,"Use exatamente 64 caracteres 0 ou 1.");return;}
  showPixels(pixels);server.send(200,"application/json",stateJson());
}
void onMqtt(char* topic,byte* payload,unsigned int length) {
  if(length>120)return;
  String value;value.reserve(length);
  for(unsigned int i=0;i<length;i++)value+=(char)payload[i];
  String command=String(WIPO_MQTT_PREFIX)+"/set/";
  if(String(topic)==command+"text" && value.length())showText(value);
#if WIPO_MATRIX
  if(String(topic)==command+"pixels" && validPixels(value))showPixels(value);
#endif
}
void connectMqtt() {
  if(!stationConnected || !strlen(WIPO_MQTT_HOST) || mqtt.connected() || millis()-lastMqttAttempt<5000)return;
  lastMqttAttempt=millis();
  String id="wipo-"+String((uint32_t)ESP.getEfuseMac(),HEX);
  String statusTopic=String(WIPO_MQTT_PREFIX)+"/status";
  bool ok=mqtt.connect(id.c_str(),WIPO_MQTT_USER,WIPO_MQTT_PASSWORD,statusTopic.c_str(),0,true,"offline");
  if(ok) {
    mqtt.subscribe((String(WIPO_MQTT_PREFIX)+"/set/text").c_str());
#if WIPO_MATRIX
    mqtt.subscribe((String(WIPO_MQTT_PREFIX)+"/set/pixels").c_str());
#endif
    mqtt.publish(statusTopic.c_str(),"online",true);publishState();
  }
}
void setup() {
  Serial.begin(115200);
  currentPixels.reserve(64);currentPixels="";for(int i=0;i<64;i++)currentPixels+='0';
#if WIPO_MATRIX
  pinMode(WIPO_MATRIX_DIN,OUTPUT);pinMode(WIPO_MATRIX_CLK,OUTPUT);pinMode(WIPO_MATRIX_CS,OUTPUT);
  digitalWrite(WIPO_MATRIX_CS,HIGH);
  maxWrite(0x0F,0); // display test off
  maxWrite(0x09,0); // no BCD decoding
  maxWrite(0x0B,7); // eight rows
  maxWrite(0x0A,5); // brightness 0..15
  maxWrite(0x0C,1); // leave shutdown mode
  renderMatrix();
#else
  Wire.begin(21,22);display.init();display.backlight();renderLcd();
#endif
  WiFi.mode(WIFI_STA);WiFi.begin(WIPO_WIFI_SSID,WIPO_WIFI_PASSWORD);
  unsigned long started=millis();while(WiFi.status()!=WL_CONNECTED && millis()-started<12000)delay(150);
  stationConnected=WiFi.status()==WL_CONNECTED;
  if(!stationConnected) {WiFi.mode(WIFI_AP);WiFi.softAP("WiPo-Display",WIPO_AP_PASSWORD);}
  Serial.print("WiPo: http://");Serial.println(stationConnected?WiFi.localIP():WiFi.softAPIP());
  mqtt.setServer(WIPO_MQTT_HOST,WIPO_MQTT_PORT);mqtt.setCallback(onMqtt);mqtt.setBufferSize(512);
  const char* requestHeaders[]={"Content-Type"};server.collectHeaders(requestHeaders,1);
  server.on("/",HTTP_GET,[](){server.send_P(200,"text/html; charset=utf-8",WEB_INDEX);});
  server.on("/app.css",HTTP_GET,[](){server.send_P(200,"text/css; charset=utf-8",WEB_CSS);});
  server.on("/app.js",HTTP_GET,[](){server.send_P(200,"text/javascript; charset=utf-8",WEB_APP);});
  server.on("/model.mjs",HTTP_GET,[](){server.send_P(200,"text/javascript; charset=utf-8",WEB_MODEL);});
  server.on("/api/state",HTTP_GET,[](){server.send(200,"application/json",stateJson());});
  server.on("/api/message",HTTP_POST,handleMessage);
  server.on("/api/pixels",HTTP_POST,handlePixels);
  server.onNotFound([](){jsonError(404,"Rota nao encontrada.");});
  server.begin();
}
void loop() {
  server.handleClient();
  if(stationConnected && WiFi.status()!=WL_CONNECTED)stationConnected=false;
  if(!stationConnected && WiFi.getMode()==WIFI_STA && WiFi.status()==WL_CONNECTED)stationConnected=true;
  connectMqtt();mqtt.loop();
#if WIPO_MATRIX
  if(!pixelMode && millis()-lastFrame>=95) {
    lastFrame=millis();scrollOffset++;
    if(scrollOffset>currentText.length()*6+8)scrollOffset=0;
    renderMatrix();
  }
#endif
}
