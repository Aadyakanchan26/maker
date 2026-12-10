// Water Flow Monitoring and Conservation Device - ESP32 with Arduino IoT Cloud
#undef CLOSED
#include <Wire.h>
#include <EEPROM.h>
#include <ESP32Servo.h>
#include <Keypad.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>  // Replaced OLED library
#include <WiFi.h>
#include <ArduinoIoTCloud.h>
#include <Arduino_ConnectionHandler.h>

// -------- Arduino IoT Cloud Libraries --------
#include "thingProperties.h"

// OLED setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Flow and Valve setup
#define FLOW_SENSOR_PIN 26
#define SERVO_PIN 13
#define BUZZER_PIN 27
#define EEPROM_SIZE 76
#define VACATION_LIMIT 100

#define BATTERY_PIN 34  // Use the correct ADC pin (GPIO 34 is good for analog input)
#define LOW_BATTERY_THRESHOLD 3.0  // Volts
#define ADC_MAX 4095.0
#define VOLTAGE_DIVIDER_RATIO 2.0  // If used (e.g., 100k-100k divider from battery to GND)
const unsigned long batteryCheckInterval = 10000;
unsigned long lastBatteryCheckTime = 0;

Servo myServo;

// Keypad setup
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowPins[ROWS] = {19, 32, 18, 15};
byte colPins[COLS] = {14, 17, 16, 12};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// Global variables
volatile int pulseCount = 0;
unsigned long lastSaveTime = 0;
unsigned long lastUpdateTime = 0;
unsigned long lastZeroFlowTime = 0;
unsigned long lastDisplayOverrideTime = 0;
bool displayOverride = false;
bool modeChangePending = false;
bool thresholdAlerted = false;
bool leakMonitorEnabled = false;
bool leakMonitorEnabled2 = false;
bool monitoring = false;

unsigned long reducedLeakStartTime = 0;
bool reducedLeakDetected = false;

float flowRate = 0.0;
float totalFlow[8] = {0};
float thresholds[8] = {0};
int currentMode = 1;
int valveState = 0;
//bool leakDetected = false;
float voltage;
void IRAM_ATTR pulseCounter() {
  pulseCount++;
}

void showStartupMessage() {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print("NIRI");
  display.setCursor(0, 20);
  display.print("SAVE WATER");
  display.display();
  delay(2000);
}

void displayStatus() {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.printf("%.1fL/m", flowRate);

  display.setTextSize(1);
  display.setCursor(0, 30);
  display.printf("M1:%.1fL", totalFlow[1]);

  if (currentMode != 1) {
    display.setCursor(64, 30);
    display.printf("M%d:%.1fL", currentMode, totalFlow[currentMode]);
  }

  display.setCursor(0, 43);
  if (valveState == 2) display.print("VALVE: CLOSED");
  else if (valveState == 1) display.print("VALVE: PARTIAL");
  else display.print("VALVE: OPEN");

  display.setCursor(0, 56);
  //display.print("Bat:");
  display.printf("Bat:%.1fV", voltage);

  display.display();
}

void openValve() {
  myServo.attach(SERVO_PIN);
  
  myServo.write(19);
  delay(1200);
  myServo.detach();
  valveState = 0;
}

/*void closeValve() {
  unsigned long time_now = 0;
  //myServo.attach(SERVO_PIN);
  time_now = millis();
  myServo.attach(SERVO_PIN);
  while(millis() < time_now + 1200)
  { myServo.write(105);
    delay(20);}
  //myServo.write(145);
  //delay(1200);
  myServo.detach();
  valveState = 2;
}*/

void closeValve() {
  myServo.attach(SERVO_PIN);
  myServo.write(125);
  delay(1200);
  myServo.detach();
  valveState = 2;
}

void partialValve() {
  myServo.attach(SERVO_PIN);
  myServo.write(85);
  delay(1200);
  myServo.detach();

  valveState = 1;
}

void buzzAlert() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(2000);
  digitalWrite(BUZZER_PIN, LOW);
}

void saveToEEPROM() {
  for (int i = 1; i <= 7; i++) EEPROM.put((i - 1) * sizeof(float), totalFlow[i]);
  for (int i = 2; i <= 4; i++) EEPROM.put((7 + i - 2) * sizeof(float), thresholds[i]);
  EEPROM.commit();
}

void loadFromEEPROM() {
  for (int i = 1; i <= 7; i++) {
    EEPROM.get((i - 1) * sizeof(float), totalFlow[i]);
    if (isnan(totalFlow[i])) totalFlow[i] = 0.0;
  }
  for (int i = 2; i <= 4; i++) {
    EEPROM.get((7 + i - 2) * sizeof(float), thresholds[i]);
    if (isnan(thresholds[i])) thresholds[i] = 0.0;
  }
}

void showModeChangePrompt() {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("Enter mode 1-8");
  display.setCursor(0, 10);
  display.print("or press B to cancel");
  display.display();
}

void setup() {
  Serial.begin(115200);
  EEPROM.begin(EEPROM_SIZE);
  pinMode(FLOW_SENSOR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR_PIN), pulseCounter, RISING);
  //myServo.setPeriodHertz(23);

  delay(100);
  if (!display.begin(0x3C, true)) {
    Serial.println("SH1106 failed");
    while (true);
  }
  display.setRotation(0); // Optional
  readBatteryVoltage();
  Serial.print("Startup Battery Voltage: ");
  Serial.println(voltage);

  if (voltage < LOW_BATTERY_THRESHOLD) {
  Serial.println("Battery too low. Entering deep sleep...");
  display.clearDisplay();
  display.display();
  /*display.setTextColor(SH110X_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print("LOW_BAT");*/
    //esp_deep_sleep_start();  // Enter deep sleep indefinitely
  }
  else
  showStartupMessage();
  loadFromEEPROM();
  openValve();
  monitoring = true;

  // Initialize Arduino IoT Cloud
  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();




}

void loop() {
  
  // Non-blocking battery check
  unsigned long currentMillis2 = millis();
  if (currentMillis2 - lastBatteryCheckTime >= batteryCheckInterval) {
    lastBatteryCheckTime = currentMillis2;
    checkBatteryLevel();
  }
  
  ArduinoCloud.update();

  char key = keypad.getKey();
  unsigned long currentMillis = millis();

  if (currentMillis - lastSaveTime > 60000) {
    saveToEEPROM();
    lastSaveTime = currentMillis;
  }

  if (currentMillis - lastUpdateTime > 1000) {
    noInterrupts();
    int pulses = pulseCount;
    pulseCount = 0;
    interrupts();

    flowRate = (pulses / 7.5);
    if (monitoring) {
      totalFlow[currentMode] += flowRate / 60.0;
      totalFlow[1] += flowRate / 60.0;
    }

    flowRateCloud = flowRate;
    mode1Flow = totalFlow[1];
    mode2Flow = totalFlow[2];
    mode3Flow = totalFlow[3];
    mode4Flow = totalFlow[4];

    if (!displayOverride || currentMillis - lastDisplayOverrideTime > 3000) {
      displayOverride = false;
    }
    displayStatus();
    lastUpdateTime = currentMillis;
  }

  if (key) {
    static int pendingMode = 0;
    if (modeChangePending) {
      if (key == 'B') {
        modeChangePending = false;
        displayStatus();
      } else if (key >= '1' && key <= '9' && pendingMode == 0) {
        pendingMode = key - '0';
        if (pendingMode >= 2 && pendingMode <= 4) {
          thresholds[pendingMode] = getThresholdFromKeypad();
        }
        currentMode = pendingMode;
        pendingMode = 0;
        monitoring = true;
        thresholdAlerted = false;
        modeChangePending = false;
        displayOverride = true;
        lastDisplayOverrideTime = millis();
        saveToEEPROM();
      }
    } else {
      if (key >= '1' && key <= '9') {
        currentMode = key - '0';
        displayOverride = true;
        lastDisplayOverrideTime = millis();
      } else if (key == 'D') {
        for (int i = 1; i <= 7; i++) totalFlow[i] = 0;
        saveToEEPROM(); leakDetected = false;
      } else if (key == 'C') {
        showModeChangePrompt();
        modeChangePending = true;
      }
    }
  }

  if (monitoring) handleModes();
  leakMonitorBackground();
  leakMonitorBackground2();
}

float getThresholdFromKeypad() {
  String input = "";
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("Enter thrsh:");
  display.display();

  while (true) {
    char k = keypad.getKey();
    if (k) {
      if (k == 'A') break;
      else if (k == 'B' && input.length() > 0) input.remove(input.length() - 1);
      else if (k == '*') input += '.';
      else if (isDigit(k)) input += k;

      display.setCursor(0, 10);
      display.fillRect(0, 10, SCREEN_WIDTH, 10, SH110X_BLACK);
      display.setTextColor(SH110X_WHITE);
      display.print(input);
      display.display();
    }
  }
  return input.toFloat();
}

void handleModes() {
  switch (currentMode) {

    case 2:
      if (!thresholdAlerted && totalFlow[2] >= thresholds[2]) {
        buzzAlert(); thresholdAlerted = true;
      }
      break;
    case 3:
      if (!thresholdAlerted && totalFlow[3] >= thresholds[3]) {
        buzzAlert(); closeValve();thresholdAlerted = true;
      }
      break;
    case 4:
      if (!thresholdAlerted && totalFlow[4] >= thresholds[4]) {
        buzzAlert(); partialValve(); thresholdAlerted = true;
      }
      break;
    case 5:
      if (!thresholdAlerted && totalFlow[5] >= VACATION_LIMIT) {
        buzzAlert(); closeValve();thresholdAlerted = true;
      }
      break;
    case 6:
      if (flowRate == 0) lastZeroFlowTime = millis();
      if (millis() - lastZeroFlowTime > 60000 && !thresholdAlerted) {
        buzzAlert();
        display.clearDisplay();
        display.setTextColor(SH110X_WHITE);
        display.setCursor(0, 0);
        display.print("Leak Suspected!");
        display.display();
        thresholdAlerted = true;
        leakDetected = true;
      }
      break;
    case 7:
      leakMonitorEnabled = true;
      currentMode = 1;
      displayOverride = true;
      lastDisplayOverrideTime = millis();
      break;
    case 8:
      leakMonitorEnabled2 = true;
      currentMode = 1;
      displayOverride = true;
      lastDisplayOverrideTime = millis();
      break;
    case 9:
    openValve();
    currentMode=1;
    break;
  }
}

void leakMonitorBackground() {
  if (!leakMonitorEnabled) return;

  if (flowRate == 0) {
    lastZeroFlowTime = millis();
  } else {
    if (millis() - lastZeroFlowTime > 60000 && !thresholdAlerted) {
      buzzAlert();
      closeValve();
      thresholdAlerted = true;

      display.clearDisplay();
      display.setTextColor(SH110X_WHITE);
      display.setCursor(0, 0);
      display.print("Leak Detected!");
      display.display();
      leakDetected = true;
    }
  }
}

void checkBatteryLevel() {
  readBatteryVoltage();
  Serial.print("Battery Voltage: ");
  Serial.println(voltage);

  if (voltage < LOW_BATTERY_THRESHOLD) {
    Serial.println("Battery too low. Going to sleep...");
    display.clearDisplay();display.display();
    //esp_deep_sleep_start();
  }
}

void readBatteryVoltage() {
  int analogValue = analogRead(BATTERY_PIN);
  voltage = ((analogValue / ADC_MAX) * 3.3+0.12) * VOLTAGE_DIVIDER_RATIO;
  //return voltage;
}

void leakMonitorBackground2() {
  if (!leakMonitorEnabled2) return;

  if (flowRate >= 0.1 && flowRate <= 0.9) {
    if (reducedLeakStartTime == 0) {
      reducedLeakStartTime = millis();
    } else if (millis() - reducedLeakStartTime > 60000) {
      if (!reducedLeakDetected) {
        reducedLeakDetected = true;
        buzzAlert();
        closeValve();
        thresholdAlerted = true;

        display.clearDisplay();
        display.setTextColor(SH110X_WHITE);
        display.setCursor(0, 0);
        display.print("Reduced flow leak detected! Valve closed.");
        display.display();
        leakDetected = true;
      }
    }
  } else {
    reducedLeakStartTime = 0;
    reducedLeakDetected = false;
  }
}
