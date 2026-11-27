/*
    Lambda Shield for Arduino Uno R4 WiFi - Main Sketch
    Original Shield logic Copyright (C) 2020 Bylund Automotive AB (GNU GPL v3)
*/

// ==========================================
// Pin & Hardware Definitions (Bylund Shield)
// ==========================================
#define CJ125_DIAG_REG_STATUS_OK       0x28FF
#define CJ125_DIAG_REG_STATUS_NOPOWER  0x2855
#define hardwareId                     0x00

#define LED_STATUS_POWER               7
#define LED_STATUS_HEATER              6
#define HEATER_OUTPUT_PIN              5
#define UB_ANALOG_INPUT_PIN            A2
#define UR_ANALOG_INPUT_PIN            A1
#define UA_ANALOG_INPUT_PIN            A0
#define UBAT_MIN                       550

// ==========================================
// Global Lambda & PID Variables
// ==========================================
int adcValue_UA = 0;
int adcValue_UR = 0;
int adcValue_UB = 0;
int adcValue_UR_Optimal = 175;
int HeaterOutput = 0;
int CJ125_Status = 0;
int HeaterStatus = 0;

int dState = 0;
int iState = 0;
const int iMax = 250;
const int iMin = -250;
const float pGain = 120.0;
const float iGain = 0.8;
const float dGain = 10.0;

unsigned long lastPidTime = 0;
const unsigned long pidInterval = 10;

// ==========================================
// Helper Calculations
// ==========================================
float getBatteryVoltage() {
  return (((float)adcValue_UB / 1023.0 * 5.0) / 49900.0) * 149900.0;
}

float getLambdaValue() {
  float uaVolt = ((float)adcValue_UA / 1023.0) * 5.0;
  return 0.65 + (uaVolt - 0.5) * 0.35; 
}

// Include Part 2 (Renamed to avoid library conflicts)
#include "WifiWebPortal.h"

// ==========================================
// PID & Sensor Functions
// ==========================================
int CalculateHeaterOutput(int input) {
  int error = adcValue_UR_Optimal - input;
  int position = input;
  float pTerm = -pGain * error;
  
  iState += error;
  if (iState > iMax) iState = iMax;
  if (iState < iMin) iState = iMin;
  
  float iTerm = -iGain * iState;
  float dTerm = -dGain * (dState - position);
  dState = position;
  
  int RegulationOutput = (int)(pTerm + iTerm + dTerm);
  if (RegulationOutput > 255) RegulationOutput = 255;
  if (RegulationOutput < 0) RegulationOutput = 0;
  return RegulationOutput;
}

void UpdateInputs() {
  adcValue_UA = analogRead(UA_ANALOG_INPUT_PIN);
  adcValue_UR = analogRead(UR_ANALOG_INPUT_PIN);
  adcValue_UB = analogRead(UB_ANALOG_INPUT_PIN);

  if (adcValue_UA > 854) adcValue_UA = 854;
  CJ125_Status = (adcValue_UB < UBAT_MIN) ? CJ125_DIAG_REG_STATUS_NOPOWER : CJ125_DIAG_REG_STATUS_OK;
}

// Helper for background tasks during blocking heat-up loops
void serviceBackgroundTasks() {
  UpdateInputs();
  handleSerialConfig();
  handleWebServer();
}

// ==========================================
// Setup & Main Loop
// ==========================================
void setup() {
  Serial.begin(115200);
  analogReadResolution(10);
  analogWriteResolution(8);

  pinMode(LED_STATUS_POWER, OUTPUT);
  pinMode(LED_STATUS_HEATER, OUTPUT);
  pinMode(HEATER_OUTPUT_PIN, OUTPUT);
  analogWrite(HEATER_OUTPUT_PIN, 0);

  initWifiPortal();
}

void loop() {
  serviceBackgroundTasks();
  
  // 1. Low battery voltage -> Turn off heating
  if (adcValue_UB < UBAT_MIN) {
    HeaterStatus = 0;
    analogWrite(HEATER_OUTPUT_PIN, 0);
    digitalWrite(LED_STATUS_POWER, LOW);  
    digitalWrite(LED_STATUS_HEATER, LOW);
    iState = 0;
  }
  
  // 2. Cold sensor -> Condensation & Ramp-up phase
  if (adcValue_UR >= 250 && adcValue_UB >= UBAT_MIN) {
    digitalWrite(LED_STATUS_POWER, HIGH);  
    digitalWrite(LED_STATUS_HEATER, LOW); 
    HeaterStatus = 1;
    
    float SupplyVoltage = getBatteryVoltage();
    int CondensationPWM = (int)((2.0 / SupplyVoltage) * 255.0);
    analogWrite(HEATER_OUTPUT_PIN, CondensationPWM);
    
    int t = 0;
    while (t < 500 && adcValue_UB >= UBAT_MIN) {
      serviceBackgroundTasks();
      t += 1;
      delay(10);
    }

    float UHeater = 8.5;
    while (adcValue_UB > UBAT_MIN && adcValue_UR > adcValue_UR_Optimal) {
      serviceBackgroundTasks();
      SupplyVoltage = getBatteryVoltage();
      CondensationPWM = (int)((UHeater / SupplyVoltage) * 255.0);
      if (CondensationPWM > 255) CondensationPWM = 255;
      analogWrite(HEATER_OUTPUT_PIN, CondensationPWM);
  
      UHeater += 0.004;
      delay(10);
    }
  }

  // 3. Operating temperature -> PID regulation
  if (adcValue_UR < 250 && adcValue_UB >= UBAT_MIN) {
    if (millis() - lastPidTime >= pidInterval) {
      lastPidTime = millis();
      
      HeaterOutput = CalculateHeaterOutput(adcValue_UR);
      analogWrite(HEATER_OUTPUT_PIN, HeaterOutput);

      digitalWrite(LED_STATUS_POWER, HIGH);  
      digitalWrite(LED_STATUS_HEATER, HIGH);
      HeaterStatus = 2;
    }
  }
}

