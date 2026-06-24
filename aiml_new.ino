#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>

// --- WiFi Credentials ---
const char* ssid = "Sau";
const char* password = "12345678";

// --- Hardware Pins ---
#define TRIG_PIN 13
#define ECHO_PIN 12
#define MOTOR_PIN 14
#define WIFI_LED 33    // Small red LED on back (Active LOW)
#define FLASH_LED 4    // Bright white Flash LED on front (Active HIGH)

// --- PWM Settings for Vibration ---
const int freq = 5000;
const int pwm_resolution = 8;

// --- Camera Pin Mapping (AI-Thinker) ---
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

WebServer server(80);

int getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 10000); 
  if (duration == 0) return -1;
  return duration * 0.034 / 2;
}

void handle_mjpeg() {
  WiFiClient client = server.client();
  String response = "HTTP/1.1 200 OK\r\nContent-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n";
  server.sendContent(response);

  while (client.connected()) {
    int dist = getDistance();
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) break;

    String header = "--frame\r\nContent-Type: image/jpeg\r\nX-Distance: " + String(dist) + "\r\nContent-Length: " + String(fb->len) + "\r\n\r\n";
    server.sendContent(header);
    client.write(fb->buf, fb->len);
    server.sendContent("\r\n");

    // Unified Warning: Vibration + Flash LED
    if (dist > 0 && dist < 60) {
      int intensity = map(dist, 5, 60, 255, 100);
      ledcWrite(MOTOR_PIN, constrain(intensity, 100, 255));
      digitalWrite(FLASH_LED, HIGH); // Turn on bright flash
    } else {
      ledcWrite(MOTOR_PIN, 0);
      digitalWrite(FLASH_LED, LOW);  // Turn off bright flash
    }

    esp_camera_fb_return(fb);
    delay(1); 
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  // LED Setup
  pinMode(WIFI_LED, OUTPUT);
  pinMode(FLASH_LED, OUTPUT);
  digitalWrite(WIFI_LED, HIGH); // Red LED OFF (Active LOW)
  digitalWrite(FLASH_LED, LOW); // Flash LED OFF (Active HIGH)
  
  // Attach PWM for Motor
  ledcAttach(MOTOR_PIN, freq, pwm_resolution);

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM; config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM; config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM; config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM; config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM; config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM; config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM; config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM; config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_QVGA; 
  config.jpeg_quality = 15;
  config.fb_count = 2;

  if (esp_camera_init(&config) != ESP_OK) return;

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  
  digitalWrite(WIFI_LED, LOW); // WiFi Success (Red LED ON)

  server.on("/mjpeg/1", handle_mjpeg);
  server.begin();
}

void loop() {
  server.handleClient();
  
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 100) {
     int d = getDistance();
     if (d > 0 && d < 40) {
        ledcWrite(MOTOR_PIN, 150);
        digitalWrite(FLASH_LED, HIGH);
     } else {
        ledcWrite(MOTOR_PIN, 0);
        digitalWrite(FLASH_LED, LOW);
     }
     lastCheck = millis();
  }
}