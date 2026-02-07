# Smart Waste Bin - Data Collection

This project allows you to capture images using an ESP32-CAM and save them to an SD card labeled by category (Plastic, Paper, Metal) for training an object detection model.

## Prerequisites

1.  **Hardware**:
    *   ESP32-CAM module (AI Thinker model recommended).
    *   FTDI Programmer (to upload code).
    *   Micro SD Card (formatted as FAT32).
    *   5V Power Supply.

2.  **Software**:
    *   Arduino IDE.
    *   ESP32 Board Support installed in Arduino IDE.

## Setup Instructions

1.  **Wiring**:
    *   Connect the ESP32-CAM to the FTDI programmer (5V, GND, U0R, U0T).
    *   **Important**: Connect GPIO 0 to GND to enter flashing mode.
    *   Insert the SD card into the ESP32-CAM.

2.  **Configuration**:
    *   Open `SmartBin_DataCollection.ino` in Arduino IDE.
    *   Edit the `ssid` and `password` variables with your WiFi credentials.

3.  **Upload**:
    *   Select Board: "AI Thinker ESP32-CAM".
    *   Upload the code.
    *   **After uploading**, disconnect GPIO 0 from GND and press the Reset button on the ESP32-CAM.

4.  **Usage**:
    *   Open the Serial Monitor (baud rate 115200).
    *   Wait for the "WiFi AP started" message.
    *   **Connect your phone/laptop to the WiFi network:**
        *   **SSID**: `SmartBin_Cam`
        *   **Password**: `password123`
    *   Open your browser and go to: `http://192.168.4.1`
    *   You will see a live video stream.
    *   Place an object (e.g., a plastic bottle) in front of the camera.
    *   Click the **Plastic** button.
    *   The image will be saved to the SD card in `/plastic/img_X.jpg`.
    *   Repeat for other objects.

## Next Steps: Training

Once you have collected enough images (aim for 50+ per category):
1.  Remove the SD card and copy the folders to your computer.
2.  Use a platform like **Edge Impulse** to train your model.
    *   Create a new project.
    *   Upload your data.
    *   Label your data (draw bounding boxes).
    *   Train an Object Detection model (e.g., FOMO for faster inference on ESP32).
    *   Deploy as an Arduino Library.
3.  Integrate the trained library back into the ESP32-CAM to perform real-time detection.
