# 🔌 Circuit Connection Diagram & Netlist

## 1. System Block Diagram
```mermaid
graph TD
    subgraph SENSORS
    IR[IR Sensor] -->|D4| UNO[Arduino Uno]
    RAIN[Rain Sensor] -->|A0| UNO
    LDR[LDR Sensor] -->|A1| UNO
    PROX[Inductive Proximity] -->|D12| UNO
    end

    subgraph ACTUATORS
    UNO -->|D6| SERVO[Servo Motor]
    UNO -->|D8,9,10,11| STEP[Stepper Driver ULN2003]
    UNO -->|D5| BUZZ[Buzzer]
    UNO -->|D7| LED[LDR Light LED]
    end

    subgraph AI_UNIT
    UNO -->|Rx=D2, Tx=D3| ESP[ESP32-CAM]
    ESP -->|WiFi| CLOUD[Blynk Cloud]
    end
    
    subgraph POWER
    BAT[5V Power Supply] --> UNO
    BAT --> ESP
    end
```

## 2. Detailed Pinout Table

### **Arduino Uno (Master Controller)**
| Arduino Pin | Component | Wire Color Recommendation | Description |
| :--- | :--- | :--- | :--- |
| **D2** | ESP32-CAM (Tx) | White | Software Serial RX (Receives data from ESP) |
| **D3** | ESP32-CAM (Rx) | Green | Software Serial TX (Sends request to ESP) |
| **D4** | IR Sensor (OUT) | Yellow | Detects trash insertion |
| **D5** | Buzzer (+) | Orange | Alarm for Metal/Wet waste |
| **D6** | Servo Motor (Sig)| Orange | Controls Dispenser Flap |
| **D7** | LDR LED (+) | Red | Lights up bin for transparency check |
| **D8** | Stepper IN1 | Blue | Motor Phase A |
| **D9** | Stepper IN2 | Pink | Motor Phase B |
| **D10** | Stepper IN3 | Yellow | Motor Phase C |
| **D11** | Stepper IN4 | Orange | Motor Phase D |
| **D12** | Proximity (Sig) | Brown | Inductive Sensor (Metal Detect) |
| **A0** | Rain Sensor (A0) | Blue | Analog Moisture Level |
| **A1** | LDR Sensor | Green | Light Level |
| **A2** | Camera LED | Purple | External Flash Trigger (Optional) |
| **5V** | **Common VCC** | **Red** | Power Bus for Sensors/Micro |
| **GND** | **Common GND** | **Black** | **Unified Ground is CRITICAL** |

### **ESP32-CAM (AI & IoT Module)**
| ESP32 Pin | Connects To | Note |
| :--- | :--- | :--- |
| **U0TXD (GPIO 1)** | Arduino D2 | Transmit Result to Arduino |
| **U0RXD (GPIO 3)** | Arduino D3 | Receive Command from Arduino (Use Voltage Divider!) |
| **5V** | External 5V | **Do not power from Arduino 5V pin if possible**, separate 5V source is better. |
| **GND** | Common GND | Must share ground with Arduino. |

### **Stepper Motor Driver (ULN2003)**
| Driver Pin | Arduino Pin |
| :--- | :--- |
| IN1 | D8 |
| IN2 | D10 |
| IN3 | D9 |
| IN4 | D11 |
| VCC | 5V |
| GND | GND |
*(Note: Code suggests sequence 8-10-9-11 for this specific library config, or standard 1-2-3-4 depending on the stepper object initialization. If motor vibrates but doesn't turn, swap the middle two wires).*

## 3. Critical Wiring Notes
1.  **Voltage Divider:** The Arduino sends 5V logic on Pin D3. The ESP32 expects 3.3V. 
    *   Connect Arduino D3 -> 1k Ohm Resistor -> ESP32 Rx.
    *   Connect ESP32 Rx -> 2k Ohm Resistor -> GND.
2.  **Shared Ground:** The standard cause of communication failure is a missing Common Ground wire between the 5V power supply, Arduino, and ESP32.
3.  **Power Supply:** Servos and Steppers draw high current. **Do not power the motors directly from the Arduino 5V pin** if possible. Use an external 5V/2A adapter and split the power lines to the Arduino and the motors.

