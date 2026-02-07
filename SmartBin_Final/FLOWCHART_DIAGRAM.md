# 🔄 System Operation Flowchart

## Logical Sequence Diagram (Step-by-Step)

The following diagram illustrates exactly what happens inside the code (`void handleObjectDetection()`) when a user interacts with the bin.

```mermaid
flowchart TD
    %% Nodes
    START([start]) --> IR{IR Sensor<br>Detects Object?}
    IR -- Yes --> PROX{Inductive Sensor<br>(Metal Check)}
    
    %% Metal Logic
    PROX -- Yes (Metal) --> SET_METAL[Set Type: METAL]
    PROX -- No --> RAIN{Rain Sensor<br>(Wet Check)}
    
    %% Wet Logic
    RAIN -- Yes (Wet) --> SET_FOOD[Set Type: FOOD]
    RAIN -- No (Dry) --> CAM_REQ[Trigger Camera Analysis]
    
    %% Camera Logic
    CAM_REQ -->|Send 'A' Signal| ESP[ESP32-CAM]
    ESP -->|Capture Image| AI[AI Model Inference]
    AI -->|Result: Plastic/Paper| ARD[Arduino Receives Data]
    
    %% Merging Paths
    SET_METAL --> MOVE
    SET_FOOD --> MOVE
    ARD --> MOVE
    
    %% Mechanical Action
    MOVE[Stepper Motor<br>Rotates to Bin Phase] --> SERVO[Servo Motor<br>Opens Flap (1 Sec)]
    SERVO --> RESET([End / Reset])

    %% Styling
    style START fill:#f9f,stroke:#333,stroke-width:2px
    style IR fill:#bbf,stroke:#333
    style PROX fill:#ff9,stroke:#333
    style RAIN fill:#9f9,stroke:#333
    style ESP fill:#fa9,stroke:#333
    style MOVE fill:#ddd,stroke:#333
    style SERVO fill:#ddd,stroke:#333
```

## Detailed Explanation of Steps

1.  **Start (IR Sensor):** The system waits safely in `loop()`. When `digitalRead(PIN_IR)` goes LOW, it knows trash is present.
2.  **Priority Sensors (Metal & Rain):** 
    *   Before powering up the camera (which consumes more energy), the Arduino checks the **Inductive Sensor** and **Rain Sensor**. 
    *   If either triggers, the decision is made instantly (0.1 seconds).
3.  **Visual AI (ESP32):**
    *   If the sensors are clear, the Arduino sends a signal on the Serial line to the ESP32.
    *   The ESP32 wakes up, flashes the LED, takes a picture, runs the Edge Impulse model, and reports back "Plastic" or "Paper".
4.  **Mechanical Sorting:**
    *   **Stepper:** Based on the decision (0=Plastic, 1=Paper, 2=Metal, 3=Food), the stepper motor calculates the shortest path (forward or backward) to reach the assigned angle.
    *   **Servo:** Once the bin is aligned, the servo rotates 90 degrees to drop the item, waits 1 second, and closes.
