# 🗑️ Smart Waste Management System (SmartBin) - Documentation

## 1. Introduction
The **Smart Waste Management System** constitutes an automated solution designed to segregate waste into four distinct categories: **Plastic, Paper, Metal, and Food (Wet Waste)**. Utilizing a combination of sensors, microcontrollers, Artificial Intelligence (Computer Vision), and **IoT (Internet of Things)** technology, this system effectively identifies, sorts, and tracks waste levels in real-time.

---

## 2. System Architecture & Technology Stack

The system is split into two main processing units that communicate with each other, plus a cloud interface:
1.  **Control Unit:** Arduino Uno
2.  **AI & IoT Unit:** ESP32-CAM
3.  **User Interface:** Blynk IoT App (Mobile)

### **A. Hardware Components**

#### **1. Microcontrollers**
*   **Arduino Uno:** The "Brain" of the physical operations. It handles sensors, motors, and decision-making logic.
*   **ESP32-CAM:** The "Eyes" and "Connectivity" of the system. It captures images for AI classification and connects to Wi-Fi to send data to the Blynk Cloud.

#### **2. Sensors**
*   **IR Sensor (Infrared):** Detects when an object is placed in the bin.
*   **Inductive Proximity Sensor:** Specifically detects **Metal** objects.
*   **Rain Sensor (Moisture Sensor):** Detects **Wet Waste** or food.
*   **LDR (Light Dependent Resistor):** Auxiliary sensor for checking object transparency.

#### **3. Actuators (Motors)**
*   **Stepper Motor (28BYJ-48):** precise rotation of the internal multi-compartment bin.
*   **Servo Motor (SG90/MG995):** Controls the flap/trapdoor mechanism.

### **B. Software & Technologies**

*   **Embedded C++:** Used for programming both the Arduino Uno and ESP32.
*   **Edge Impulse (Machine Learning):**
    *   A custom Image Classification model running on the ESP32-CAM.
    *   Trained to identify Plastic, Paper, and Metal visually.
*   **Blynk IoT Platform:**
    *   **Real-time Dashboard:** Displays the count of Plastic, Paper, Metal, and Food items on a mobile app.
    *   **Notification System:** Sends a "Bin Full" alert to the user's phone when any category reaches 10 items.
    *   **Cloud Connectivity:** The ESP32 connects to home Wi-Fi to push data to the Blynk cloud.

---

## 3. How It Works (Step-by-Step Flow)

### **Step 1: Detection**
*   User drops waste -> **IR Sensor** detects it -> System wakes up.

### **Step 2: Immediate Sensor Checks (Fast Path)**
1.  **Wet/Food Check:** **Rain Sensor** detects moisture.
    *   *If Wet:* Classified as **Food**.
2.  **Metal Check:** **Inductive Sensor** detects metal.
    *   *If Metal:* Classified as **Metal**.

### **Step 3: AI Visual Analysis (Smart Path)**
If the object is dry and non-metal (e.g., Plastic bottle, Paper ball):
1.  Arduino requests a scan.
2.  ESP32-CAM captures an image using the **OV2640 Camera**.
3.  The **Edge Impulse Model** analyzes the image.
4.  Result (e.g., "Plastic") is sent back to Arduino.

### **Step 4: IoT Data Sync (Blynk)**
1.  Once classified, the ESP32 updates the counters (e.g., Plastic Count +1).
2.  The new values are sent over **Wi-Fi** to the **Blynk App**.
3.  If a bin is full (Count >= 10), a **Notification** pops up on the phone: *"Plastic Tub is Full! Please Empty."*

### **Step 5: Physical Sorting**
1.  Arduino calculates the steps needed to align the correct bin.
2.  **Stepper Motor** rotates the bin.
3.  **Servo Motor** opens the flap to drop the item.

---

## 4. Technical Details for Exhibition

### **The AI Model (Edge Impulse)**
*   **Input:** 240x240 RGB Images.
*   **Model:** Quantized Neural Network (MobileNetV2).
*   **Performance:** ~90% Accuracy, ~300ms inference time.

### **IoT Features (Blynk)**
*   **Template ID:** `TMPL3PEn1PLV4`
*   **Virtual Pins:**
    *   V0: Plastic Count
    *   V1: Paper Count
    *   V2: Metal Count
    *   V3: Unknown Count
    *   V4: Last Detected Label
    *   V6: Reset Button (Remote Clear)
    *   V7: Food Count

### **Motors & Physics**
*   The **Stepper Motor** uses a calculated path to rotate efficiency (Forward/Backward logic) to reach positions (0, 339, 876, 1357 steps) representing the 4 quadrants.

---

## 5. Wiring / Pinout Summary

**Arduino Uno:**
*   **D4:** IR Sensor
*   **D12:** Inductive Proximity Sensor
*   **A0:** Rain Sensor
*   **A1:** LDR Sensor
*   **D6:** Servo Motor
*   **D8-D11:** Stepper Motor
*   **D2/D3:** Serial Comms to ESP32

**ESP32-CAM:**
*   **GPIO 1 (Tx) / GPIO 3 (Rx):** Communication with Arduino
*   **Wi-Fi Antenna:** Connected to 2.4GHz Network

---

## 6. 🎓 Quick Explanation Guide for Students (Exhibition Speech)

**"What makes this bin 'Smart'?"**
> "It doesn't just open the lid—it *thinks*. It uses AI to see what you threw away and sorts it for you. Plus, it's connected to the Internet!"

**"How do you monitor the waste?"**
> "We use the **Blynk IoT App**. Look at this phone—it shows us exactly how much plastic, paper, or metal is inside the bin in real-time. If it gets full, the bin sends a notification to the cleaner's phone!"

**"How does it distinguish Plastic from Paper?"**
> "We trained a Neural Network (a small brain) on the ESP32 camera. It takes a picture and analyzes the texture and shape. Plastic is usually shiny and clear, while paper is matte and crumpled."

**"What happens if I pour water in it?"**
> "The moisture sensor will detect it immediately and sort it into the 'Wet Waste' data stream and compartment, keeping the dry recyclables clean."

---

*Documentation created for Science Exhibition Presentation (IoT Version).*
