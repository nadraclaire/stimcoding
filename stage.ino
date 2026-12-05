// this is code for the stage.

#include <AccelStepper.h> 
#include <stdlib.h> 
#include <math.h> 
 
// Choose ONE axis to test: 
// X: STEP = 2, DIR = 5 
// Y: STEP = 3, DIR = 6 
// Z: STEP = 4, DIR = 7 
const byte STEP_PIN = 2; 
const byte DIR_PIN = 5; 
const byte ENABLE_PIN = 8; 
 
// Leave at zero for the initial pulse test. 
// After measuring, enter the calculated value and upload again. 
const float STEPS_PER_MM = 5.0080; 
 
// Slow initial settings, in pulses/second and pulses/second^2. 
// These do not specify physical speed until calibration is known. 
const float MAX_SPEED = 100.0; 
const float ACCELERATION = 50.0; 
 
AccelStepper stage(AccelStepper::DRIVER, STEP_PIN, DIR_PIN); 
 
char line[32]; 
byte lineLength = 0; 
bool discardLine = false; 
bool moving = false; 
 
void handleCommand(char *command) { 
// Immediate pulse stop; keeps drivers enabled to hold position. 
if (command[0] == '!' && command[1] == '\0') { 
stage.setCurrentPosition(stage.currentPosition()); 
moving = false; 
Serial.println(F("Stopped. Remeasure before continuing.")); 
return; 
} 
 
if (moving) { 
Serial.println(F("Busy. Wait for DONE or send !")); 
return; 
} 
 
if (command[0] != 's' && command[0] != 'm') { 
Serial.println(F("Use s10, s-10, m2.54, or !")); 
return; 
} 
 
char *end; 
float value = strtod(command + 1, &end); 
 
if (end == command + 1 || *end != '\0' || !isfinite(value)) { 
Serial.println(F("Invalid number.")); 
return; 
} 
 
float pulses; 
 
if (command[0] == 's') { 
if (value != floor(value)) { 
Serial.println(F("Use a whole number of pulses.")); 
return; 
} 
pulses = value; 
} else { 
if (STEPS_PER_MM <= 0.0) { 
Serial.println(F("Calibrate STEPS_PER_MM first.")); 
return; 
} 
pulses = value * STEPS_PER_MM; 
} 
 
// A pulse-count cap, NOT a physical travel limit. 
if (!isfinite(pulses) || fabs(pulses) > 10000.0) { 
Serial.println(F("Too many pulses for one test.")); 
return; 
} 
 
long count = lround(pulses); 
 
if (count == 0) { 
Serial.println(F("Requested movement rounds to zero pulses.")); 
return; 
} 
 
// Each command is a relative move from the current position. 
stage.setCurrentPosition(0); 
stage.move(count); 
moving = true; 
 
Serial.print(F("Sending pulses: ")); 
Serial.println(count); 
} 
 
void setup() { 
// Disable drivers while configuring. 
digitalWrite(ENABLE_PIN, HIGH); 
pinMode(ENABLE_PIN, OUTPUT); 
 
stage.setMaxSpeed(MAX_SPEED); 
stage.setAcceleration(ACCELERATION); 
stage.setMinPulseWidth(5); 
 
Serial.begin(115200); 
Serial.println(F("One-axis calibration test")); 
Serial.println(F("s10 = +10 pulses; s-10 = -10 pulses")); 
Serial.println(F("m2.54 = +2.54 mm after calibration")); 
Serial.println(F("! = immediate pulse stop")); 
Serial.println(F("Ready. No automatic movement.")); 
 
// Common CNC Shield V3 enable is active LOW. 
// Drivers remain enabled after moves, including Z holding. 
digitalWrite(ENABLE_PIN, LOW); 
} 
 
void loop() { 
stage.run(); 
 
if (moving && stage.distanceToGo() == 0) { 
moving = false; 
Serial.println(F("DONE: pulses sent; measure actual travel.")); 
} 
 
// Read without blocking motor stepping. 
if (Serial.available() > 0) { 
char c = Serial.read(); 
 
if (c == '\n' || c == '\r') { 
if (discardLine) { 
Serial.println(F("Command too long; discarded.")); 
} else if (lineLength > 0) { 
line[lineLength] = '\0'; 
handleCommand(line); 
} 
lineLength = 0; 
discardLine = false; 
} else if (!discardLine) { 
if (lineLength < sizeof(line) - 1) { 
line[lineLength++] = c; 
} else { 
discardLine = true; 
} 
} 
} 
} 
 
