#include <Servo.h>
#include <Stepper.h>
#include <SoftwareSerial.h>

// ==========================
// PIN DEFINITIONS
// ==========================
#define PIN_IR 4
#define PIN_LED_LDR 7  // LED for LDR
#define PIN_LED_CAM A2 // LED for Camera
#define PIN_SERVO 6
#define PIN_RAIN A0
#define PIN_LDR A1
#define PIN_BUZZER 5
#define PIN_PROX 12 // Inductive Proximity Sensor (PNP NO)

// Stepper Pins 
#define STEPPER_IN1 8
#define STEPPER_IN2 9
#define STEPPER_IN3 10
#define STEPPER_IN4 11

// Software Serial
SoftwareSerial espSerial(2, 3); 

const int STEPS_PER_REV = 2048; 
Stepper myStepper(STEPS_PER_REV, STEPPER_IN1, STEPPER_IN2, STEPPER_IN3, STEPPER_IN4);

Servo myservo;

// ==========================
// THRESHOLDS & VARS
// ==========================
const int RAIN_THRESHOLD = 400; // Lowered to prevent false positives 
const int LDR_THRESHOLD = 800;  


const int BIN_STEPS[4] = {0, 512, 1024, 1536};
int currentBinIndex = 0; // Assume start at Plastic

// Metal Latch Timer
unsigned long lastMetalTime = 0; 

// Forward Declaration
void handleObjectDetection(bool initialMetalDetect);
void moveToBin(int targetBin);
void powerOffStepper();

void setup() {
  Serial.begin(9600);     
  espSerial.begin(9600);  

  pinMode(PIN_IR, INPUT);
  pinMode(PIN_LED_LDR, OUTPUT);
  pinMode(PIN_LED_CAM, OUTPUT); 
  pinMode(PIN_RAIN, INPUT);
  pinMode(PIN_LDR, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_PROX, INPUT);

  // Servo Init
  myservo.attach(PIN_SERVO);
  myservo.write(0); 
  delay(500);
  myservo.detach(); 

  // User confirmed 10 RPM works with "8, 10, 9, 11" sequence
  myStepper.setSpeed(5); 
  powerOffStepper(); // Ensure off at start

  Serial.println("Smart Bin Arduino Ready.");
  digitalWrite(PIN_LED_LDR, LOW);
  digitalWrite(PIN_LED_CAM, LOW);
  digitalWrite(PIN_BUZZER, LOW);
}

void loop() {
  if (espSerial.available()) {
    Serial.write(espSerial.read());
  }

  // 1. READ SENSORS
  int irState = digitalRead(PIN_IR);
  int proxState = digitalRead(PIN_PROX);
  
  // 2. LATCH METAL (Keep memory for 1 second)
  if (proxState == HIGH) {
    lastMetalTime = millis();
  }
  
  bool metalRecentlySeen = (millis() - lastMetalTime < 1000);

  // 3. TRIGGER IF: IR Object OR Metal Recently Seen
  if (irState == LOW || metalRecentlySeen) { 
    delay(50); // Debounce
    handleObjectDetection(metalRecentlySeen);
  }
}

void handleObjectDetection(bool initialMetalDetect) {
  Serial.println("\nObject Detected! Starting Sequence...");
  
  // 1. Turn ON LDR LED 
  digitalWrite(PIN_LED_LDR, HIGH);
  delay(500); 

  // 2. Check LDR
  int ldrVal = analogRead(PIN_LDR);
  Serial.print("LDR Value: "); Serial.println(ldrVal);
  bool isLikelyPlastic = (ldrVal > LDR_THRESHOLD); 
  if(isLikelyPlastic) Serial.println("LDR Analysis: Likely Plastic");

  // Turn OFF LDR LED
  digitalWrite(PIN_LED_LDR, LOW);

  // 3. Check Rain Sensor
  int rainVal = analogRead(PIN_RAIN);
  Serial.print("Rain Value: "); Serial.println(rainVal);
  bool isWet = (rainVal < RAIN_THRESHOLD);
  
  // 4. Check Proximity Sensor (Metal)
  // Logic: either it triggered the loop initially OR it's active now
  int currentProx = digitalRead(PIN_PROX);
  bool isMetal = (initialMetalDetect || currentProx == HIGH); 
  
  if(isMetal) Serial.println("Proximity: Metal Detected! (Skipping Camera)");

  // 5. Handling Logic
  String resultType = "Unknown"; // Default fail-safe
  bool received = false;

  // PRIORITY 1: Wet -> FOOD Tub
  if (isWet) {
      Serial.println("ALARM: Wet Waste Detected -> Food Tub");
      for(int i=0; i<3; i++) {
        digitalWrite(PIN_BUZZER, HIGH); delay(200);
        digitalWrite(PIN_BUZZER, LOW); delay(200);
      }
      resultType = "Food"; // CHANGED from Paper
      received = true; 
  } 
  // PRIORITY 2: Proximity -> Metal Tub
  else if (isMetal) {
      Serial.println("ALARM: Metal Detected -> Metal Tub");
       resultType = "Metal";
       received = true;
  }
  // PRIORITY 3: Camera Analysis
  else {
      // CLEAR BUFFER
      while(espSerial.available()) espSerial.read(); 
      Serial.println("Requesting Camera Analysis...");
      
      // 1. Trigger Camera First (as requested to prevent power spike)
      espSerial.write('A'); 
      
      // 2. Wait slightly to stagger power load
      delay(300); 

      // 3. Turn ON Camera LED (Flash)
      // ESP32 waits 800ms anyway, so this is safe
      digitalWrite(PIN_LED_CAM, HIGH); 
    
      unsigned long startTime = millis();
      while (millis() - startTime < 15000) { 
        if (espSerial.available()) {
          String line = espSerial.readStringUntil('\n'); 
          line.trim();
          Serial.print("ESP32 Raw: "); Serial.println(line);
          
          if (line.startsWith("R:")) {
            resultType = line.substring(2);
            received = true;
            break;
          }
        }
      }
      // Turn OFF Camera LED
      digitalWrite(PIN_LED_CAM, LOW);
  }

  // Fallback if Camera Failed
  if (!received && !isWet && !isMetal) {
    Serial.println("Error: Timeout waiting for ESP32.");
    resultType = "Unknown"; 
  }

  Serial.print("Result: "); Serial.println(resultType);

  // User Request: "ADD UNKOWN TO PLASTIC TUB"
  if (resultType.equalsIgnoreCase("Unknown")) {
      Serial.println("Handling Unknown -> Treating as Plastic");
      resultType = "Plastic";
  }

  // Fusion Logic REMOVED per user request (Paper was being forced to Plastic)
  // if (!isMetal && !isWet && resultType.equalsIgnoreCase("Paper") && isLikelyPlastic) {
  //   Serial.println("Fusion: Override Camera (Paper) -> LDR (Plastic)");
  //   resultType = "Plastic";
  // } 

  // Sorting Target Bin Index
  // 0=Plastic, 1=Paper, 2=Metal, 3=Food
  int targetBinIndex = 0; 
  if (resultType.equalsIgnoreCase("Paper")) targetBinIndex = 1; 
  else if (resultType.equalsIgnoreCase("Metal")) targetBinIndex = 2; 
  else if (resultType.equalsIgnoreCase("Food")) targetBinIndex = 3; 
  else targetBinIndex = 0; // Plastic
  
  moveToBin(targetBinIndex);
  
  // Drop Item
  Serial.println("Dropping Item...");
  myservo.attach(PIN_SERVO); 
  for (int pos = 7; pos <= 65; pos += 2) { 
    myservo.write(pos);              
    delay(15);
  }
  delay(1000); 
  for (int pos = 65; pos >= 7; pos -= 2) { 
    myservo.write(pos);              
    delay(15);
  }
  delay(500);
  myservo.detach(); 

  Serial.println("Sequence Complete.");
  delay(2000); 
}

void moveToBin(int targetBin) {
  if (targetBin == currentBinIndex) return;

  // Calculate strict difference in steps
  long currentPos = BIN_STEPS[currentBinIndex];
  long targetPos = BIN_STEPS[targetBin];
  long stepsToMove = targetPos - currentPos;
  
  // Forward Only Logic (Wrap around 2048 steps)
  if (stepsToMove < 0) {
    stepsToMove += 2048; 
  }

  Serial.print("Bin: "); Serial.print(currentBinIndex); 
  Serial.print(" -> "); Serial.print(targetBin);
  Serial.print(" | FWD Steps: "); Serial.println(stepsToMove);

  myStepper.step(stepsToMove);
  currentBinIndex = targetBin;
  
  powerOffStepper(); // SAVE POWER!
}

void powerOffStepper() {
  digitalWrite(8, LOW);
  digitalWrite(9, LOW);
  digitalWrite(10, LOW);
  digitalWrite(11, LOW);
}
