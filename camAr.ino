#include "esp_camera.h"
#include <WiFi.h>

const char* ssid = "KT_EA85";
const char* password = "ag4thgHa";

void startCameraServer();
void handle_jpg_stream();

#define PART_BOUNDARY "123456789000000000000987654321"
static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

void setup() {
  Serial.begin(115200);
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = 5;
  config.pin_d1 = 18;
  config.pin_d2 = 19;
  config.pin_d3 = 21;
  config.pin_d4 = 36;
  config.pin_d5 = 39;
  config.pin_d6 = 34;
  config.pin_d7 = 35;
  config.pin_xclk = 0;
  config.pin_pclk = 22;
  config.pin_vsync = 25;
  config.pin_href = 23;
  config.pin_sccb_sda = 26;
  config.pin_sccb_scl = 27;
  config.pin_pwdn = 32;
  config.pin_reset = -1;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  if(psramFound()){
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    while(true) delay(1000);
  }
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  startCameraServer();
}

#include <WebServer.h>
WebServer server(80);

void loop() {
  server.handleClient();
}

void startCameraServer(){
  server.on("/stream", HTTP_GET, [](){ handle_jpg_stream(); });
  server.on("/", HTTP_GET, [](){
    String s = "<html><body><img src=\"/stream\" /></body></html>";
    server.send(200,"text/html",s);
  });
  server.begin();
}

void handle_jpg_stream(){
  WiFiClient client = server.client();
  String response = String("HTTP/1.1 200 OK\r\nContent-Type: ") + _STREAM_CONTENT_TYPE + "\r\nConnection: close\r\n\r\n";
  client.print(response);
  while(true){
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) { break; }
    client.print(_STREAM_BOUNDARY);
    char part[64];
    sprintf(part, _STREAM_PART, fb->len);
    client.print(part);
    client.write(fb->buf, fb->len);
    esp_camera_fb_return(fb);
    if(!client.connected()) break;
  }
}
