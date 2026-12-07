
#include <Arduino.h>
 
#include <AccelStepper.h> 

#include <math.h> 

  

const byte STEP_PIN = 2; 

const byte DIR_PIN = 5; 

const byte ENABLE_PIN = 8; 

  

const float STEPS_PER_MM = 5.008f; 

const float TRAVEL_MM = 10.0f; 

const float MAX_SPEED = 20.0f;     // pulses per second 

const float ACCELERATION = 10.0f; // pulses per second squared 

const unsigned long PAUSE_MS = 1000; 

  

const long OUTBOUND_PULSES = lroundf(TRAVEL_MM * STEPS_PER_MM); 

  

AccelStepper stage(AccelStepper::DRIVER, STEP_PIN, DIR_PIN); 

  

bool cycling = false; 

bool goingOut = false; 

bool pausing = false; 

unsigned long arrivedAt = 0; 

  

void setup() { 

  digitalWrite(ENABLE_PIN, HIGH); 

  pinMode(ENABLE_PIN, OUTPUT); 

  

  stage.setMaxSpeed(MAX_SPEED); 

  stage.setAcceleration(ACCELERATION); 

  stage.setMinPulseWidth(5); 

  

  Serial.begin(115200); 

  digitalWrite(ENABLE_PIN, LOW); 

  

  Serial.println(F("X-axis test: send g to start or ! to stop.")); 

} 

  

void loop() { 

  while (Serial.available() > 0) { 

    const char command = Serial.read(); 

  

    if (command == '!') { 

      cycling = false; 

      pausing = false; 

      stage.setCurrentPosition(stage.currentPosition()); 

      Serial.println(F("Stopped. Check position before restarting.")); 

    } else if (command == 'g' && !cycling) { 

      stage.setCurrentPosition(0); 

      goingOut = true; 

      pausing = false; 

      cycling = true; 

      stage.moveTo(OUTBOUND_PULSES); 

      Serial.println(F("Moving out 10 mm nominal.")); 

    } 

  } 

  

  if (!cycling) { 

    return; 

  } 

  

  stage.run(); 

  

  if (stage.distanceToGo() != 0) { 

    return; 

  } 

  

  if (!pausing) { 

    pausing = true; 

    arrivedAt = millis(); 

    if (goingOut) { 

      Serial.println(F("Outbound move complete.")); 

    } else { 

      Serial.println(F("Return move complete.")); 

    } 

    return; 

  } 

  

  if (millis() - arrivedAt >= PAUSE_MS) { 

    goingOut = !goingOut; 

    stage.moveTo(goingOut ? OUTBOUND_PULSES : 0); 

    pausing = false; 

  } 

} 
