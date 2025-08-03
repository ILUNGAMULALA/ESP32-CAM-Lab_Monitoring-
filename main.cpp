#include <WiFi.h>
#include <HTTPClient.h>
#include "base64.h"

#include <personal_pretective_equipment_inferencing.h>
#include "edge-impulse-sdk/dsp/image/image.hpp"
#include "esp_camera.h"

// -------------------- CAMERA MODEL CONFIG --------------------
#define CAMERA_MODEL_AI_THINKER
#if defined(CAMERA_MODEL_AI_THINKER)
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
#endif

// -------------------- SETTINGS --------------------
#define EI_CAMERA_RAW_FRAME_BUFFER_COLS 320
#define EI_CAMERA_RAW_FRAME_BUFFER_ROWS 240
#define EI_CAMERA_FRAME_BYTE_SIZE 3

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* local_server_url = "http://192.168.1.100:5000/send-email"; // Your PC IP

uint8_t *snapshot_buf;
static bool is_initialised = false;

// Timestamp for 2-minute interval
unsigned long lastEmailTime = 0;
const unsigned long EMAIL_INTERVAL = 120000; // 2 minutes in ms

// -------------------- CAMERA CONFIG --------------------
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

// -------------------- FUNCTION DECLARATIONS --------------------
bool ei_camera_init(void);
bool ei_camera_capture(uint32_t img_width, uint32_t img_height, uint8_t *out_buf);
void send_mail_alert(String label, float score);
static int ei_camera_get_data(size_t offset, size_t length, float *out_ptr);

// -------------------- SETUP --------------------
void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    Serial.println("Connecting to WiFi...");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected!");

    if (!ei_camera_init()) {
        Serial.println("Failed to initialize camera!");
        while (1) delay(1000);
    }

    Serial.println("Camera initialized. Starting inference in 2s...");
    ei_sleep(2000);
}

// -------------------- LOOP --------------------
void loop() {
    snapshot_buf = (uint8_t*)malloc(EI_CAMERA_RAW_FRAME_BUFFER_COLS * EI_CAMERA_RAW_FRAME_BUFFER_ROWS * EI_CAMERA_FRAME_BYTE_SIZE);
    if (!snapshot_buf) {
        Serial.println("Failed to allocate snapshot buffer");
        return;
    }

    if (!ei_camera_capture(EI_CLASSIFIER_INPUT_WIDTH, EI_CLASSIFIER_INPUT_HEIGHT, snapshot_buf)) {
        Serial.println("Failed to capture image");
        free(snapshot_buf);
        return;
    }

    ei::signal_t signal;
    signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
    signal.get_data = &ei_camera_get_data;

    ei_impulse_result_t result = { 0 };
    EI_IMPULSE_ERROR err = run_classifier(&signal, &result, false);

    if (err != EI_IMPULSE_OK) {
        Serial.printf("Classifier error: %d\n", err);
        free(snapshot_buf);
        return;
    }

    // Detection check
    bool detected = false;
    String detected_label = "";
    float detected_score = 0.0;

#if EI_CLASSIFIER_OBJECT_DETECTION == 1
    for (uint32_t i = 0; i < result.bounding_boxes_count; i++) {
        ei_impulse_result_bounding_box_t bb = result.bounding_boxes[i];
        if (bb.value > 0.6) {
            detected = true;
            detected_label = String(bb.label);
            detected_score = bb.value;
        }
    }
#else
    for (uint16_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
        if (result.classification[i].value > 0.6) {
            detected = true;
            detected_label = String(ei_classifier_inferencing_categories[i]);
            detected_score = result.classification[i].value;
        }
    }
#endif

    if (detected && millis() - lastEmailTime >= EMAIL_INTERVAL) {
        send_mail_alert(detected_label, detected_score);
        lastEmailTime = millis();
    }

    free(snapshot_buf);
    delay(2000);
}

// -------------------- CAMERA INITIALIZATION --------------------
bool ei_camera_init(void) {
    if (is_initialised) return true;
    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) return false;
    is_initialised = true;
    return true;
}

// -------------------- CAMERA CAPTURE --------------------
bool ei_camera_capture(uint32_t img_width, uint32_t img_height, uint8_t *out_buf) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return false;

    bool converted = fmt2rgb888(fb->buf, fb->len, PIXFORMAT_JPEG, snapshot_buf);
    esp_camera_fb_return(fb);

    if (!converted) return false;
    return true;
}

// -------------------- SEND EMAIL ALERT --------------------
void send_mail_alert(String label, float score) {
    if (WiFi.status() != WL_CONNECTED) return;

    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("Snapshot failed for email");
        return;
    }

    String imageBase64 = base64::encode(fb->buf, fb->len);
    esp_camera_fb_return(fb);

    String payload = "{\"label\":\"" + label + "\", \"confidence\":" + String(score, 2) + ", \"image\":\"" + imageBase64 + "\"}";

    HTTPClient http;
    http.begin(local_server_url);
    http.addHeader("Content-Type", "application/json");

    int responseCode = http.POST(payload);
    if (responseCode > 0) {
        Serial.println("Email alert sent to local server");
    } else {
        Serial.printf("Email alert failed: %d\n", responseCode);
    }
    http.end();
}

// -------------------- SIGNAL FUNCTION FOR EDGE IMPULSE --------------------
static int ei_camera_get_data(size_t offset, size_t length, float *out_ptr) {
    size_t pixel_ix = offset * 3;
    for (size_t i = 0; i < length; i++) {
        out_ptr[i] = (snapshot_buf[pixel_ix + 2] << 16) +
                     (snapshot_buf[pixel_ix + 1] << 8) +
                      snapshot_buf[pixel_ix];
        pixel_ix += 3;
    }
    return 0;
}
