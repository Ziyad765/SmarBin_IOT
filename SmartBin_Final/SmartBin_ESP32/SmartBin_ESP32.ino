/* Includes ---------------------------------------------------------------- */
// 1. BLYNK CONFIGURATION
// ============================================
#define BLYNK_TEMPLATE_ID "TMPL3PEn1PLV4"      
#define BLYNK_TEMPLATE_NAME "Smart Bin"     
#define BLYNK_AUTH_TOKEN "goeUGR6bgupLem3M8visuP7LBftfUqBR"    

#define BLYNK_PRINT Serial

#include <BlynkSimpleEsp32.h>
#include <the_last_inferencing.h>
#include "edge-impulse-sdk/dsp/image/image.hpp"
#include "esp_camera.h"
#include <WiFi.h>

// 2. WIFI CREDENTIALS (HOME ROUTER)
// ============================================
char ssid[] = "Ziyad";              
char pass[] = "12345678"; 

// 3. CAMERA PINS
// ============================================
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

/* Constant defines -------------------------------------------------------- */
#define EI_CAMERA_RAW_FRAME_BUFFER_COLS           320
#define EI_CAMERA_RAW_FRAME_BUFFER_ROWS           240
#define EI_CAMERA_FRAME_BYTE_SIZE                 3

/* Private variables ------------------------------------------------------- */
static bool debug_nn = false; 
static bool is_initialised = false;
uint8_t *snapshot_buf; 

// Stats Globals
int count_plastic = 0;
int count_paper = 0;
int count_metal = 0;
int count_food = 0; // NEW
int count_unknown = 0;
String last_label = "None";

static camera_config_t camera_config = {
    .pin_pwdn = PWDN_GPIO_NUM,
    .pin_reset = RESET_GPIO_NUM,
    .pin_xclk = XCLK_GPIO_NUM,
    .pin_sscb_sda = SIOD_GPIO_NUM,
    .pin_sscb_scl = SIOC_GPIO_NUM,
    .pin_d7 = Y9_GPIO_NUM,
    .pin_d6 = Y8_GPIO_NUM,
    .pin_d5 = Y7_GPIO_NUM,
    .pin_d4 = Y6_GPIO_NUM,
    .pin_d3 = Y5_GPIO_NUM,
    .pin_d2 = Y4_GPIO_NUM,
    .pin_d1 = Y3_GPIO_NUM,
    .pin_d0 = Y2_GPIO_NUM,
    .pin_vsync = VSYNC_GPIO_NUM,
    .pin_href = HREF_GPIO_NUM,
    .pin_pclk = PCLK_GPIO_NUM,
    .xclk_freq_hz = 20000000,
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,
    .pixel_format = PIXFORMAT_JPEG, 
    .frame_size = FRAMESIZE_QVGA,   
    .jpeg_quality = 12, 
    .fb_count = 1,       
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
};

// Helper to update Blynk
void updateBlynk() {
  Blynk.virtualWrite(V0, count_plastic);
  Blynk.virtualWrite(V1, count_paper);
  Blynk.virtualWrite(V2, count_metal);
  Blynk.virtualWrite(V3, count_unknown);
  Blynk.virtualWrite(V4, last_label);
  Blynk.virtualWrite(V7, count_food); 
}

// BLYNK: Reset Button Handler (Virtual Pin V6)
BLYNK_WRITE(V6) {
  int value = param.asInt();
  if (value == 1) {
    count_plastic = 0;
    count_paper = 0;
    count_metal = 0;
    count_food = 0;
    count_unknown = 0;
    Serial.println("Counters Reset via Blynk");
    updateBlynk();
  }
}

/**
* @brief      Arduino setup function
*/
void setup()
{
    // DISABLE BROWNOUT DETECTOR
    #include "soc/soc.h"
    #include "soc/rtc_cntl_reg.h"
    WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

    Serial.begin(9600); 

    if (ei_camera_init() == false) {
        Serial.println("ERR: Cam Init Fail");
    }

    // Connect to Blynk
    Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

    // Signal Ready
    Serial.println("ESP32 Ready. WiFi Connected.");
    
    // Status Flash
    pinMode(4, OUTPUT);
    for(int i=0; i<3; i++) { digitalWrite(4, HIGH); delay(100); digitalWrite(4, LOW); delay(100); }
    
    // Allocate buffer once
    snapshot_buf = (uint8_t*)malloc(EI_CAMERA_RAW_FRAME_BUFFER_COLS * EI_CAMERA_RAW_FRAME_BUFFER_ROWS * EI_CAMERA_FRAME_BYTE_SIZE);

    updateBlynk(); // Init values
}


/**
* @brief      Get data and run inferencing
*/
void performInference()
{
    if(snapshot_buf == nullptr) {
        Serial.println("ERR: Buf Alloc Fail");
        return;
    }

    String final_decision = "Unknown";
    float highest_confidence_global = 0.0;

    // Retry Loop
    for(int attempt = 1; attempt <= 3; attempt++) {
        
        Serial.printf("--- Attempt %d ---\n", attempt);
        
        // 1. Stabilization Delay
        if(attempt == 1) delay(800); 
        else delay(200);

        // 2. FLUSH: Capture and discard first frame safely
        camera_fb_t * fb_trash = esp_camera_fb_get();
        if (fb_trash) {
           esp_camera_fb_return(fb_trash);
        }
        delay(100);

        String winner_this_attempt = "Unknown";
        float score_this_attempt = 0;

        // Best-of-3 Frames (Real Frame Capture)
        for(int f=0; f<3; f++) {
            
            // Capture
            if (ei_camera_capture((size_t)EI_CLASSIFIER_INPUT_WIDTH, (size_t)EI_CLASSIFIER_INPUT_HEIGHT, snapshot_buf) == false) {
                Serial.println("ERR: Capture Fail");
                continue;
            }

            ei::signal_t signal;
            signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
            signal.get_data = &ei_camera_get_data;

            ei_impulse_result_t result = { 0 };
            EI_IMPULSE_ERROR err = run_classifier(&signal, &result, debug_nn);
            if (err != EI_IMPULSE_OK) {
                Serial.printf("ERR: Classifier (%d)\n", err);
                continue;
            }

            float frame_max = 0;
            String frame_lbl = "Unknown";

            #if EI_CLASSIFIER_OBJECT_DETECTION == 1
                for (uint32_t i = 0; i < result.bounding_boxes_count; i++) {
                    auto bb = result.bounding_boxes[i];
                    if (bb.value == 0) continue;
                    if (bb.value > frame_max) { frame_max = bb.value; frame_lbl = String(bb.label); }
                }
            #else
                for (uint16_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
                    if (result.classification[i].value > frame_max) {
                        frame_max = result.classification[i].value;
                        frame_lbl = String(ei_classifier_inferencing_categories[i]);
                    }
                }
            #endif

            Serial.printf("  Frame %d: %s (%.2f)\n", f+1, frame_lbl.c_str(), frame_max);

            if (frame_max > score_this_attempt) {
                score_this_attempt = frame_max;
                winner_this_attempt = frame_lbl;
            }
            delay(50);
        }

        // Normalize
        if(winner_this_attempt.equalsIgnoreCase("plastic")) winner_this_attempt = "Plastic";
        if(winner_this_attempt.equalsIgnoreCase("paper")) winner_this_attempt = "Paper";
        if(winner_this_attempt.equalsIgnoreCase("metal")) winner_this_attempt = "Metal";
        if(winner_this_attempt.equalsIgnoreCase("food")) winner_this_attempt = "Food"; // NEW

        // Check if this attempt yielded a valid result
        if (score_this_attempt > 0.40) { 
             final_decision = winner_this_attempt;
             highest_confidence_global = score_this_attempt;
             break; // Found it! Stop retrying.
        } else {
             // Keep track of the "best bad result" just in case, but stay in loop
             if(score_this_attempt > highest_confidence_global) {
                 highest_confidence_global = score_this_attempt;
                 final_decision = "Unknown"; 
             }
        }
    }

    // Final Stats Update & Notification Logic
    bool notify = false;
    String fullTub = "";

    if (final_decision != "Unknown") { 
       if (final_decision == "Plastic") { count_plastic++; if(count_plastic >= 10) { notify=true; fullTub="Plastic"; } }
       else if (final_decision == "Paper") { count_paper++; if(count_paper >= 10) { notify=true; fullTub="Paper"; } }
       else if (final_decision == "Metal") { count_metal++; if(count_metal >= 10) { notify=true; fullTub="Metal"; } }
       else if (final_decision == "Food") { count_food++; if(count_food >= 10) { notify=true; fullTub="Food"; } }
       last_label = final_decision;
    } else {
       count_unknown++; 
       if(count_unknown >= 10) { notify=true; fullTub="Unknown"; }
       last_label = "Unknown";
    }
    
    // UPDATE BLYNK
    updateBlynk();
    
    // SEND NOTIFICATION
    if (notify) {
        String msg = fullTub + " Tub is Full (10 items)! Please Empty.";
        Blynk.logEvent("bin_full", msg);
        Serial.println("Blynk Notification Sent: " + msg);
    }

    Serial.print("R:");
    Serial.println(final_decision);
}

void loop() {
    Blynk.run(); // Start Blynk
    
    // Wait for command
    if (Serial.available()) {
        char cmd = Serial.read();
        if (cmd == 'A' || cmd == 'c') {
             performInference();
        }
        // Flush
        while(Serial.available()) Serial.read(); 
    }
    // Small delay
    delay(10);
}

/**
 * @brief   Setup image sensor & start streaming
 *
 * @retval  false if initialisation failed
 */
bool ei_camera_init(void) {
    if (is_initialised) return true;
    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
      Serial.printf("Camera init failed with error 0x%x\n", err);
      return false;
    }
    sensor_t * s = esp_camera_sensor_get();
    if (s->id.PID == OV3660_PID) {
      s->set_vflip(s, 1); // flip it back
      s->set_brightness(s, 1); // up the brightness just a bit
      s->set_saturation(s, 0); // lower the saturation
    }
    is_initialised = true;
    return true;
}

/**
 * @brief      Stop streaming of sensor data
 */
void ei_camera_deinit(void) {
    esp_err_t err = esp_camera_deinit();
    if (err != ESP_OK) return;
    is_initialised = false;
    return;
}


/**
 * @brief      Capture, rescale and crop image
 *
 * @param[in]  img_width     width of output image
 * @param[in]  img_height    height of output image
 * @param[in]  out_buf       pointer to store output image, NULL may be used
 *                           if ei_camera_frame_buffer is to be used for capture and resize/cropping.
 *
 * @retval     false if not initialised, image captured, rescaled or cropped failed
 *
 */
bool ei_camera_capture(uint32_t img_width, uint32_t img_height, uint8_t *out_buf) {
    bool do_resize = false;
    if (!is_initialised) return false;
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return false;

   bool converted = fmt2rgb888(fb->buf, fb->len, PIXFORMAT_JPEG, snapshot_buf);
   esp_camera_fb_return(fb);
   if(!converted) return false;

    if ((img_width != EI_CAMERA_RAW_FRAME_BUFFER_COLS)
        || (img_height != EI_CAMERA_RAW_FRAME_BUFFER_ROWS)) {
        do_resize = true;
    }

    if (do_resize) {
        ei::image::processing::crop_and_interpolate_rgb888(
        out_buf,
        EI_CAMERA_RAW_FRAME_BUFFER_COLS,
        EI_CAMERA_RAW_FRAME_BUFFER_ROWS,
        out_buf,
        img_width,
        img_height);
    }
    return true;
}

static int ei_camera_get_data(size_t offset, size_t length, float *out_ptr)
{
    size_t pixel_ix = offset * 3;
    size_t pixels_left = length;
    size_t out_ptr_ix = 0;
    while (pixels_left != 0) {
        out_ptr[out_ptr_ix] = (snapshot_buf[pixel_ix + 2] << 16) + (snapshot_buf[pixel_ix + 1] << 8) + snapshot_buf[pixel_ix];
        out_ptr_ix++;
        pixel_ix+=3;
        pixels_left--;
    }
    return 0;
}
