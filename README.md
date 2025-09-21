# Waste Segregation System (ESP32-CAM)

## Overview
This project is an automated waste segregation system using an ESP32-CAM module, IR sensor, servo motor, and Google Gemini AI API. The system detects waste, captures an image, classifies it as dry or wet using AI, and sorts it into the correct bin using a servo motor.

## Features
- **Automatic Waste Detection:** Uses an IR sensor to detect objects.
- **Image Capture:** ESP32-CAM captures an image of the detected waste.
- **AI Classification:** Sends the image to Google Gemini API for classification (dry/non-biodegradable or wet/biodegradable).
- **Servo Sorting:** Moves a servo to direct waste to the correct bin.
- **WiFi Connectivity:** Connects to WiFi for API access.
- **Debounce Logic:** Prevents multiple triggers from a single detection.

## Hardware Requirements
- ESP32-CAM (AI Thinker)
- IR Sensor
- Servo Motor (e.g., SG90)
- Flash LED (optional)
- Jumper wires
- Power supply (5V recommended)

## Pin Configuration
| Component   | Pin         |
|-------------|-------------|
| IR Sensor   | GPIO 12     |
| Servo Motor | GPIO 13     |
| Flash LED   | GPIO 4      |
| Camera Pins | See code    |

Camera pins are set for AI Thinker ESP32-CAM. Refer to the code for details.

## Software Requirements
- Arduino IDE (with ESP32 board support)
- Required libraries:
  - ArduinoJson
  - ESP32Servo
  - esp_camera
  - WiFi
  - HTTPClient
  - Base64

## Setup Instructions
1. **Install Libraries:**
   - Use Arduino Library Manager to install the required libraries.
2. **Configure WiFi:**
   - Set your WiFi SSID and password in the code:
     ```cpp
     const char* ssid = "WiFiSSID";
     const char* password = "WiFiPassword";
     ```
3. **Gemini API Key:**
   - Obtain a Gemini API key from Google.
   - Replace `YOUR_GEMINI_API_KEY_HERE` in the code.
4. **Upload Code:**
   - Select the correct board and port in Arduino IDE.
   - Upload `waste-seg-code.ino` to your ESP32-CAM.
5. **Connect Hardware:**
   - Wire the IR sensor, servo, and flash LED as per pin configuration.
   - Power the ESP32-CAM.

## How It Works
1. **Detection:** IR sensor detects an object.
2. **Image Capture:** ESP32-CAM takes a photo.
3. **Classification:** Image is sent to Gemini API. The AI returns `0` for dry waste, `1` for wet waste.
4. **Sorting:** Servo moves to the corresponding bin angle.
5. **Debounce:** System waits 3 seconds before next detection.

## Code Structure
- **setup()**: Initializes serial, pins, WiFi, camera, and servo.
- **loop()**: Monitors IR sensor, triggers classification and sorting.
- **setupCamera()**: Configures camera settings.
- **captureAndEncodeImage()**: Captures and encodes image to Base64.
- **classifyWaste()**: Sends image to Gemini API and parses response.
- **moveServo()**: Moves servo based on classification.
- **setupWiFi()**: Connects to WiFi.

## API Details
- **Endpoint:** `https://generativelanguage.googleapis.com/v1beta/models/gemini-1.5-flash:generateContent?key=YOUR_GEMINI_API_KEY_HERE`
- **Payload:** Contains prompt and Base64-encoded image.
- **Response:** AI returns `0` (dry) or `1` (wet).

## Troubleshooting
- **Camera Init Failed:** Check wiring and power supply.
- **WiFi Not Connecting:** Verify SSID/password and signal strength.
- **Servo Not Moving:** Check connections and power.
- **API Errors:** Ensure valid Gemini API key and internet access.

## License
This project is open-source. Feel free to modify and use for educational or personal purposes.

## Author
Created by sanskaar.

---
For questions or support, open an issue or contact the author.
