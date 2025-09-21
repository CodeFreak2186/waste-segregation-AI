#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "esp_camera.h"
#include "Base64.h"
#include <ESP32Servo.h>

// ==== WiFi Credentials ====
const char* ssid = "WiFiSSID";
const char* password = "WiFiPassword";

// ==== Gemini API Settings ====
const char* GEMINI_API_KEY = "YOUR_GEMINI_API_KEY_HERE";  // Replace with your actual Gemini API key
String GEMINI_URL = "https://generativelanguage.googleapis.com/v1beta/models/gemini-1.5-flash:generateContent?key=" + String(GEMINI_API_KEY);
const char* GEMINI_MAX_TOKENS = "200";

// ==== IR Sensor & Servo Pins ====
#define IR_PIN 12
#define SERVO_PIN 13
#define FLASH_LED_PIN 4

Servo myServo;

// ==== Servo Angles ====
int dryAngle = 30;   // angle for dry waste
int wetAngle = 120;  // angle for wet waste

// ==== Camera Pins (AI Thinker ESP32-CAM) ====
#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22

// ==========================
//       DEBOUNCE SETTINGS
// ==========================
unsigned long lastDetectionTime = 0;
const unsigned long debounceDelay = 3000;  // 3 seconds

// Global frame buffer
camera_fb_t* fb = NULL;

// ==========================
//       CAMERA SETUP
// ==========================
void setupCamera() {
  // Deinitialize camera first
  esp_camera_deinit();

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
  config.frame_size = FRAMESIZE_SVGA;
  config.jpeg_quality = 12;  // higher quality
  config.fb_count = 1;

  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("Camera init failed!");
    while (true)
      ;
  }

  // Extra image tuning
  sensor_t* s = esp_camera_sensor_get();
  s->set_brightness(s, 1);
  s->set_contrast(s, 1);
  s->set_saturation(s, 1);
  s->set_gainceiling(s, GAINCEILING_2X);

  Serial.println("Camera ready!");
}

// ==========================
//       HELPER FUNCTIONS
// ==========================
String captureAndEncodeImage() {
  if (fb != NULL) {
    esp_camera_fb_return(fb);
    fb = NULL;
  }
  setupCamera();
  digitalWrite(FLASH_LED_PIN, HIGH);
  delay(50);

  fb = esp_camera_fb_get();
  digitalWrite(FLASH_LED_PIN, LOW);
  if (!fb) {
    Serial.println("Camera capture failed!");
    return "";
  }

  String imageBase64 = base64::encode(fb->buf, fb->len);
  return imageBase64;
}

int classifyWaste() {
  String imageBase64 = captureAndEncodeImage();
  if (imageBase64 == "") return -1;
  String prompt = "You are an extremely strict waste classifier. "
                  "Classify the object in the image into ONLY one of two categories: "
                  "Output a SINGLE DIGIT with no explanation: "
                  "0 = dry/non-biodegradable waste, "
                  "1 = wet/biodegradable waste. "
                  "If you are uncertain or the classification is unclear, ALWAYS output 1. "
                  "Do not output anything else besides 0 or 1.";

  String payload = "{\"contents\":[{\"parts\":[{\"text\":\"" + prompt + "\"},"
                                                                        "{\"inlineData\":{\"mimeType\":\"image/jpeg\",\"data\":\""
                   + imageBase64 + "\"}}]}]}";


  HTTPClient http;
  http.begin(GEMINI_URL);
  http.addHeader("Content-Type", "application/json");

  int httpResponseCode = http.POST(payload);
  int result = -1;

  if (httpResponseCode == 200) {
    String response = http.getString();
    Serial.println("Gemini response: " + response);

    DynamicJsonDocument doc(2048);
    deserializeJson(doc, response);

    if (doc["candidates"][0]["content"]["parts"][0]["text"].is<String>()) {
      String output = doc["candidates"][0]["content"]["parts"][0]["text"].as<String>();
      output.trim();
      Serial.println("Parsed output: " + output);

      if (output == "0") result = 0;
      else if (output == "1") result = 1;
    }
  } else {
    Serial.printf("HTTP Error: %d\n", httpResponseCode);
  }

  http.end();
  return result;
}

void moveServo(int classification) {
  if (classification == 0) {
    Serial.println("Dry waste → moving servo to dry bin");
    myServo.write(dryAngle);
    delay(300);
    myServo.write(90);
  } else if (classification == 1) {
    Serial.println("Wet waste → moving servo to wet bin");
    myServo.write(wetAngle);
    delay(300);
    myServo.write(90);
  } else {
    Serial.println("Invalid classification, servo not moved.");
    myServo.write(wetAngle);
    delay(300);
    myServo.write(dryAngle);
    delay(300);
    myServo.write(90);

  }
}

// ==========================
//          SETUP
// ==========================
void setup() {
  Serial.begin(115200);
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  pinMode(IR_PIN, INPUT);
  myServo.attach(SERVO_PIN);
  myServo.write(90);  // neutral position

  setupWiFi();
  setupCamera();
}

// ==========================
//          LOOP
// ==========================
void loop() {
  unsigned long currentTime = millis();

  // IR sensor detection with debounce
  if (digitalRead(IR_PIN) == LOW && (currentTime - lastDetectionTime > debounceDelay)) {
    Serial.println("Object detected via IR! Capturing image...");

    int classification = classifyWaste();
    moveServo(classification);

    lastDetectionTime = currentTime;  // update last detection
  }

  delay(100);  // small delay
}

// ==========================
//       WIFI SETUP
// ==========================
void setupWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}
