# Smart Bin System - Final Implementation

## Overview
This system uses an Arduino Uno for sensor control (IR, Rain, LDR) and motor actuation (Stepper, Servo), and an ESP32-CAM for Object Detection (Edge Impulse) and Web Dashboard.

## Wiring Guide

### Arduino Uno Connections
| Component | Pin | Note |
|-----------|-----|------|
| **IR Sensor** | D4 | Detects object presence |
| **Rain Sensor** | A0 | Analog read (Moisture check) |
| **LDR Sensor** | A1 | Analog read (Transparency check) |
| **LED** | D7 | Illuminates object for camera/LDR |
| **Servo Motor** | D6 | Controls drop flap |
| **Stepper (IN1)**| D8 | 28BYJ-48 Driver IN1 |
| **Stepper (IN3)**| D9 | 28BYJ-48 Driver IN3 |
| **Stepper (IN2)**| D10| 28BYJ-48 Driver IN2 |
| **Stepper (IN4)**| D11| 28BYJ-48 Driver IN4 |
| **ESP32 Rx** | D3 | Arduino Tx (Use Voltage Divider!) |
| **ESP32 Tx** | D2 | Arduino Rx |
| **GND** | GND | Common Ground with ESP32 |

**CRITICAL WARNING:** Arduino outputs 5V. ESP32 inputs are 3.3V. You MUST use a voltage divider (e.g., 1k & 2k resistors) between Arduino D3 and ESP32 Rx. Connecting directly may damage the ESP32.

### ESP32-CAM Connections
| Component | Pin | Note |
|-----------|-----|------|
| **Arduino Tx** | GPIO 3 (U0RXD) | Receive Command 'A' |
| **Arduino Rx** | GPIO 1 (U0TXD) | Send Result 'R:Label' |
| **Power** | 5V/GND | Common Ground required! |

*Note: While programming ESP32, disconnect the Serial connection to Arduino to avoid conflict.*

## Installation Steps

1. **Edge Impulse Library (ESP32)**
   - Open `SmartBin_ESP32/SmartBin_ESP32.ino`.
   - Install your Edge Impulse Arduino Library (Sketch -> Include Library -> Add .ZIP Library).
   - Uncomment the `#include <Your_Project_inferencing.h>` line.
   - Delete the `Dummy Stubs` section.
   - Uncomment and adapt the `run_classifier` code in `performInference()`.

2. **Upload Code**
   - Upload `SmartBin_Arduino.ino` to Arduino Uno.
   - Upload `SmartBin_ESP32.ino` to ESP32-CAM (Select 'AI Thinker ESP32-CAM' board).

3. **Usage**
   - Power on.
   - Connect WiFi to `SmartBin_Cam`.
   - Go to `http://192.168.4.1/` (or the IP printed on Serial).
   - Place object. IR triggers -> LED ON -> Camera Scans -> Bin Sorts.
