#include "esp_camera.h"
#include "Arduino.h"
#include "FS.h"                // SD Card ESP32
#include "SD_MMC.h"            // SD Card ESP32
#include "soc/soc.h"           // Disable brownour problems
#include "soc/rtc_cntl_reg.h"  // Disable brownour problems
#include "driver/rtc_io.h"
#include <EEPROM.h>            // read and write from flash memory
#include <base64.h>

#include <WiFi.h>
#include <String.h>
#include <HTTPClient.h>
#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h> 

//Constants unique to user
const String WiFi_SSID = String(""); //PUT WIFI NAME HERE
const String WiFi_Password = String(""); //PUT WIFI PASSWORD HERE
const String Gemini_API_Key = String(""); //PUT GOOGLE GEMINI API KEY HERE

void connectToWiFi(){

  //Attempt WiFi connection with given SSID and password
  WiFi.begin(WiFi_SSID, WiFi_Password);
  while (WiFi.status() != WL_CONNECTED) {
    //Waiting for connection...
    delay(500);
    Serial.print(".");
  }
  Serial.println("WiFi connected");

}
 
// define the number of bytes you want to access
#define EEPROM_SIZE 1
 
// Pin definition for CAMERA_MODEL_AI_THINKER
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
 
int pictureNumber = 0;
camera_fb_t *fb = NULL;
HTTPClient https;

#define SERVO_PIN 33 //ESP32 pin GPIO26 connected to servo motor
#define BUTTON_PIN 6 // Pin connected to button
const int frequency = 200; // Hz
bool lastButtonState = HIGH;
bool currentButtonState = HIGH;

Servo servoMotor;
 
void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); //disable brownout detector
 
  Serial.begin(115200);
  //Serial.setDebugOutput(true);
  //Serial.println();

  // //Servo setup
  // servoMotor.attach(32); //Attatches the servo on ESP32 pin
  // servoMotor.write(90); //Start at neutral position

  //Button setup
  
  //Camera configuration setup
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_LATEST; 
  
  if(psramFound()){
    config.frame_size = FRAMESIZE_QVGA; // FRAMESIZE_ + QVGA|CIF|VGA|SVGA|XGA|SXGA|UXGA
    config.jpeg_quality = 10;
    config.fb_count = 3;
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 12;
    config.fb_count = 3;
  }
  
  // Init Camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }

  // initialize EEPROM with predefined size
  EEPROM.begin(EEPROM_SIZE);
  pictureNumber = EEPROM.read(0) + 1;
  
  // Turns off the ESP32-CAM white on-board LED (flash) connected to GPIO 4
  pinMode(4, OUTPUT);
  digitalWrite(4, LOW);
  rtc_gpio_hold_en(GPIO_NUM_4);

  connectToWiFi();

}

void capturePicture(){
  fb = esp_camera_fb_get();  
 
  if(!fb) {
    Serial.println("Camera capture failed");
    return;
  } else {
    Serial.println("Camera capture succeeded");
  }

  String temp = base64::encode(fb->buf, fb->len);

  String payload = String("{\"contents\":[{\"role\":\"user\",\"parts\":[{\"text\":\"Respond with just 2 if item is recyclable, and 1 if not, and 0 if no object is recognized\"},{\"inlineData\":{\"mimeType\":\"image/png\",\"data\":\"" + temp + "\"}}]}]}");
  int httpCode = https.POST(payload);

  if(httpCode > 0) {
    DynamicJsonDocument doc(1024);
    deserializeJson(doc, https.getString());
    Serial.print((String)doc["candidates"][0]["content"]["parts"][0]["text"]);
    controlMotor(((String)doc["candidates"][0]["content"]["parts"][0]["text"]).toInt());
  } else {
    Serial.print("HTTPS request failed.");
  }

  esp_camera_fb_return(fb);
}
 
void loop() {

  https.begin("https://generativelanguage.googleapis.com/v1beta/models/gemini-1.5-flash:generateContent?key=" + Gemini_API_Key);
  https.addHeader("Content-Type", "application/json");
  capturePicture();

  delay(3000);

}

void controlMotor (int isRecyclable) {
  if (isRecyclable == 2) {
    servoMotor.write(30);
    Serial.println("Item is recyclable - Moving servo to 30");
  } else if(isRecyclable == 1) {
    servoMotor.write(120);
    Serial.println("Item is non-recyclable - Moving servo to 120");
  } else {
    Serial.println("Item not recognized");
  }
  delay(2000);
  servoMotor.write(90); //Go back to neutral position
}
