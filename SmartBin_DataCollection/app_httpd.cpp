#include "esp_camera.h"
#include <WiFi.h>
#include "FS.h"
#include "SD_MMC.h"
#include "esp_http_server.h"
#include "Arduino.h"

// Helper to create directory
void createDir(fs::FS &fs, const char * path){
  Serial.printf("Creating Dir: %s\n", path);
  if(fs.exists(path)){
    return;
  }
  if(fs.mkdir(path)){
    Serial.println("Dir created");
  } else {
    Serial.println("mkdir failed");
  }
}

// Helper to save image
String saveImage(fs::FS &fs, const char * folder) {
  // Find next available filename
  int fileNum = 1;
  String path;
  while(true) {
    path = String(folder) + "/img_" + String(fileNum) + ".jpg";
    if(!fs.exists(path)) {
      break;
    }
    fileNum++;
  }

  // 1. Switch to High Resolution (UXGA)
  sensor_t * s = esp_camera_sensor_get();
  if (s->id.PID == OV2640_PID) {
    s->set_framesize(s, FRAMESIZE_UXGA);
  }
  
  // 2. Skip a frame to let the sensor stabilize/adjust
  camera_fb_t * fb = esp_camera_fb_get();
  esp_camera_fb_return(fb);
  delay(200); // Small delay for auto-exposure

  // 3. Capture High Quality Image
  fb = esp_camera_fb_get();
  if(!fb) {
    Serial.println("Camera capture failed");
    // Switch back to low res before returning
    if (s->id.PID == OV2640_PID) s->set_framesize(s, FRAMESIZE_QVGA);
    return "Camera capture failed";
  }

  File file = fs.open(path, FILE_WRITE);
  if(!file){
    Serial.println("Failed to open file for writing");
    esp_camera_fb_return(fb);
    // Switch back to low res before returning
    if (s->id.PID == OV2640_PID) s->set_framesize(s, FRAMESIZE_QVGA);
    return "Failed to open file";
  }

  file.write(fb->buf, fb->len); 
  Serial.printf("Saved file to path: %s\n", path.c_str());
  file.close();
  esp_camera_fb_return(fb);
  
  // 4. Switch back to Low Resolution (QVGA) for streaming
  if (s->id.PID == OV2640_PID) {
    s->set_framesize(s, FRAMESIZE_QVGA);
  }
  
  return "Saved: " + path;
}

// HTML Index Page
static const char PROGMEM INDEX_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body { font-family: Arial; text-align: center; margin:0px auto; padding-top: 30px; background-color: #f4f4f4; }
    h1 { color: #333; }
    .img-container { position: relative; display: inline-block; }
    img { width: auto; max-width: 100%; height: auto; border: 5px solid #555; border-radius: 10px; min-height: 200px; background: #ddd; }
    .btn-group { margin-top: 20px; }
    button { padding: 15px 30px; font-size: 18px; margin: 10px; cursor: pointer; border: none; border-radius: 5px; color: white; }
    .btn-plastic { background-color: #e67e22; }
    .btn-paper { background-color: #3498db; }
    .btn-metal { background-color: #95a5a6; }
    .btn-reload { background-color: #555; font-size: 14px; padding: 10px 20px; margin-top: 10px; }
    #status { margin-top: 20px; font-weight: bold; color: green; font-size: 1.2em; }
  </style>
</head>
<body>
  <h1>Smart Waste Bin Data Collection</h1>
  <div class="img-container">
    <img id="photo" alt="Live Stream">
  </div>
  <br>
  <button class="btn-reload" onclick="window.location.reload();">Reload Page</button>
  
  <div class="btn-group">
    <button class="btn-plastic" onclick="capture('plastic')">Plastic</button>
    <button class="btn-paper" onclick="capture('paper')">Paper</button>
    <button class="btn-metal" onclick="capture('metal')">Metal</button>
  </div>
  <div id="status">Ready</div>
  <script>
    function capture(label) {
      var photo = document.getElementById("photo");
      var status = document.getElementById("status");
      
      // 1. Stop the stream to free up the camera
      // We add a random query param to ensure the browser actually closes the old connection and opens a new one later
      var currentSrc = photo.src;
      photo.src = ""; 
      status.innerHTML = "Pausing stream...";
      
      // 2. Wait for the ESP32 to release the camera resource (stream handler to exit)
      setTimeout(function() {
        status.innerHTML = "Saving " + label + "...";
        status.style.color = "orange";
        
        var xhr = new XMLHttpRequest();
        xhr.open("GET", "/capture?label=" + label, true);
        xhr.onload = function() {
          if (xhr.status === 200) {
            status.innerHTML = xhr.responseText;
            status.style.color = "green";
          } else {
            status.innerHTML = "Error saving image";
            status.style.color = "red";
          }
          // 3. Restart the stream
          // Add a timestamp to bypass cache
          photo.src = "/stream?t=" + new Date().getTime();
        };
        xhr.onerror = function() {
            status.innerHTML = "Request failed";
            status.style.color = "red";
            photo.src = "/stream?t=" + new Date().getTime();
        };
        xhr.send();
      }, 500); // Wait 500ms to allow stream loop to exit
    }
    
    window.onload = function() {
      // Initial load
      document.getElementById("photo").src = "/stream";
      
      document.getElementById("photo").onload = function() {
        console.log("Stream loaded");
      };
      document.getElementById("photo").onerror = function() {
        console.log("Stream error");
        // Don't show error immediately as we intentionally break it during capture
      };
    };
  </script>
</body>
</html>
)rawliteral";

static esp_err_t index_handler(httpd_req_t *req){
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, INDEX_HTML, HTTPD_RESP_USE_STRLEN);
}

// Global flag to manage camera access
static bool isCapturing = false;

static esp_err_t stream_handler(httpd_req_t *req){
  camera_fb_t * fb = NULL;
  esp_err_t res = ESP_OK;
  size_t _jpg_buf_len = 0;
  uint8_t * _jpg_buf = NULL;
  char * part_buf[64];

  res = httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=123456789000000000000987654321");
  if(res != ESP_OK){
    return res;
  }

  while(true){
    // Pause streaming if capturing an image
    if (isCapturing) {
      vTaskDelay(100 / portTICK_PERIOD_MS);
      continue;
    }

    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Camera capture failed");
      res = ESP_FAIL;
    } else {
      if(fb->format != PIXFORMAT_JPEG){
        bool jpeg_converted = frame2jpg(fb, 80, &_jpg_buf, &_jpg_buf_len);
        esp_camera_fb_return(fb);
        fb = NULL;
        if(!jpeg_converted){
          Serial.println("JPEG compression failed");
          res = ESP_FAIL;
        }
      } else {
        _jpg_buf_len = fb->len;
        _jpg_buf = fb->buf;
      }
    }
    if(res == ESP_OK){
      size_t hlen = snprintf((char *)part_buf, 64, "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", _jpg_buf_len);
      res = httpd_resp_send_chunk(req, (const char *)part_buf, hlen);
    }
    if(res == ESP_OK){
      res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
    }
    if(res == ESP_OK){
      res = httpd_resp_send_chunk(req, "\r\n--123456789000000000000987654321\r\n", 37);
    }
    if(fb){
      esp_camera_fb_return(fb);
      fb = NULL;
      _jpg_buf = NULL;
    } else if(_jpg_buf){
      free(_jpg_buf);
      _jpg_buf = NULL;
    }
    if(res != ESP_OK){
      break;
    }
  }
  return res;
}

static esp_err_t capture_handler(httpd_req_t *req){
  char buf[32];
  if (httpd_req_get_url_query_str(req, buf, sizeof(buf)) == ESP_OK) {
      char label[16];
      if (httpd_query_key_value(buf, "label", label, sizeof(label)) == ESP_OK) {
          
          // Signal stream to pause
          isCapturing = true;
          // Give stream time to release buffer
          vTaskDelay(200 / portTICK_PERIOD_MS);
          
          String folder = "/" + String(label);
          String result = saveImage(SD_MMC, folder.c_str());
          
          // Resume stream
          isCapturing = false;
          
          httpd_resp_send(req, result.c_str(), HTTPD_RESP_USE_STRLEN);
          return ESP_OK;
      }
  }
  httpd_resp_send(req, "Invalid Request", HTTPD_RESP_USE_STRLEN);
  return ESP_FAIL;
}

void startCameraServer(){
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;

  httpd_uri_t index_uri = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = index_handler,
    .user_ctx  = NULL
  };

  httpd_uri_t stream_uri = {
    .uri       = "/stream",
    .method    = HTTP_GET,
    .handler   = stream_handler,
    .user_ctx  = NULL
  };

  httpd_uri_t capture_uri = {
    .uri       = "/capture",
    .method    = HTTP_GET,
    .handler   = capture_handler,
    .user_ctx  = NULL
  };
  
  httpd_handle_t stream_httpd = NULL;
  if (httpd_start(&stream_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(stream_httpd, &index_uri);
    httpd_register_uri_handler(stream_httpd, &stream_uri);
    httpd_register_uri_handler(stream_httpd, &capture_uri);
  }
}
