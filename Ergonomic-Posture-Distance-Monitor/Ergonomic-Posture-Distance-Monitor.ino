#include "esp_camera.h"
#include <Arduino.h>

// ==========================================
// AI-Thinker ESP32-CAM Pin Definitions
// ==========================================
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

// ==========================================
// Alert Hardware Pins (Common Cathode RGB + Buzzer)
// ==========================================
const int RED_PIN    = 12;
const int GREEN_PIN  = 13;
const int BLUE_PIN   = 14;
const int BUZZER_PIN = 15;

// ==========================================
// Posture & Timing Configuration
// ==========================================
const unsigned long CALIBRATION_DELAY_MS = 5000;   // 5 seconds to sit in good posture at startup
const unsigned long ALERT_THRESHOLD_MS   = 180000; // 3 minutes (3 * 60 * 1000 ms) of persistent poor posture
const unsigned long LOOP_INTERVAL_MS     = 500;    // Sampling interval (0.5s)
const float DARKENING_DROP_RATIO         = 0.18f;   // 18% drop in center-frame brightness indicates leaning close

// State variables
float baselineBrightness = 0.0f;
bool isCalibrated = false;
unsigned long poorPostureStartTime = 0;
bool isPoorPostureActive = false;
unsigned long lastSampleTime = 0;

// Helper: Set RGB LED color (Common Cathode -> HIGH = ON, LOW = OFF)
void setLedColor(bool red, bool green, bool blue) {
  digitalWrite(RED_PIN, red ? HIGH : LOW);
  digitalWrite(GREEN_PIN, green ? HIGH : LOW);
  digitalWrite(BLUE_PIN, blue ? HIGH : LOW);
}

// Helper: Brief buzzer beep for Tier 3 escalation
void triggerBriefBuzzer() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(250);
  digitalWrite(BUZZER_PIN, LOW);
}

// Compute average grayscale brightness across the center region of the frame
float getCenterFrameBrightness(camera_fb_t *fb) {
  if (!fb || fb->width == 0 || fb->height == 0) {
    return -1.0f;
  }

  int width = fb->width;
  int height = fb->height;

  // Center 40% bounding box (20% margin on all sides)
  int xStart = width / 5;
  int xEnd   = (width * 4) / 5;
  int yStart = height / 5;
  int yEnd   = (height * 4) / 5;

  long sum = 0;
  long count = 0;

  // Step by 2 pixels for fast execution on ESP32
  for (int y = yStart; y < yEnd; y += 2) {
    for (int x = xStart; x < xEnd; x += 2) {
      int index = y * width + x;
      if (index < (int)fb->len) {
        sum += fb->buf[index];
        count++;
      }
    }
  }

  if (count == 0) return -1.0f;
  return (float)sum / (float)count;
}

bool initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_GRAYSCALE;

  // Use QQVGA (160x120) for fast, low-memory edge processing
  config.frame_size   = FRAMESIZE_QQVGA;
  config.jpeg_quality = 12;
  config.fb_count     = 1;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    return false;
  }

  // Stabilize sensor exposure & gain where supported
  sensor_t *s = esp_camera_sensor_get();
  if (s != nullptr) {
    s->set_exposure_ctrl(s, 1);
    s->set_gain_ctrl(s, 1);
  }

  return true;
}

void calibrateBaseline() {
  Serial.println("Sit in your ergonomic posture. Calibrating baseline...");
  setLedColor(false, false, true); // Blue indicator during calibration
  delay(CALIBRATION_DELAY_MS);

  const int samples = 10;
  float total = 0.0f;
  int validSamples = 0;

  for (int i = 0; i < samples; i++) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (fb) {
      float brightness = getCenterFrameBrightness(fb);
      if (brightness >= 0.0f) {
        total += brightness;
        validSamples++;
      }
      esp_camera_fb_return(fb);
    }
    delay(150);
  }

  if (validSamples > 0) {
    baselineBrightness = total / (float)validSamples;
    isCalibrated = true;
    Serial.printf("Calibration complete. Baseline brightness: %.2f\n", baselineBrightness);
    setLedColor(false, true, false); // Green = Ready / Good posture
  } else {
    baselineBrightness = 128.0f;
    isCalibrated = true;
    Serial.println("Fallback baseline set to 128.00");
    setLedColor(false, true, false);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(false);

  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  setLedColor(false, false, false);
  digitalWrite(BUZZER_PIN, LOW);

  if (!initCamera()) {
    Serial.println("System halted due to camera initialization error.");
    while (true) {
      setLedColor(true, false, false);
      delay(500);
      setLedColor(false, false, false);
      delay(500);
    }
  }

  calibrateBaseline();
}

void loop() {
  unsigned long currentMillis = millis();
  if (currentMillis - lastSampleTime < LOOP_INTERVAL_MS) {
    return;
  }
  lastSampleTime = currentMillis;

  if (!isCalibrated) {
    return;
  }

  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Failed to capture frame");
    return;
  }

  float currentBrightness = getCenterFrameBrightness(fb);
  esp_camera_fb_return(fb);

  if (currentBrightness < 0.0f) {
    return;
  }

  // Dynamic threshold relative to baseline brightness
  float dynamicThreshold = baselineBrightness * (1.0f - DARKENING_DROP_RATIO);
  bool poorPostureDetected = (currentBrightness < dynamicThreshold);

  if (poorPostureDetected) {
    if (!isPoorPostureActive) {
      isPoorPostureActive = true;
      poorPostureStartTime = currentMillis;
    }

    unsigned long elapsedPoorTime = currentMillis - poorPostureStartTime;

    if (elapsedPoorTime >= ALERT_THRESHOLD_MS) {
      // Tier 3: Persistent poor posture (> 3 minutes) -> Red LED + brief buzzer
      setLedColor(true, false, false);
      triggerBriefBuzzer();
    } else {
      // Tier 2: Immediate soft visual warning -> Blue LED
      setLedColor(false, false, true);
    }
  } else {
    // Tier 1: Good posture -> Green LED
    isPoorPostureActive = false;
    poorPostureStartTime = 0;
    setLedColor(false, true, false);
  }
}