#include <Arduino.h>
#include "globals.h"
#include "sensor_manager.h"


bool spinActive = false;
bool spinStatusChanged = false;

bool currentLightDetected = false;

unsigned long lastLightSeen = 0;

unsigned long sensorReadTimer = 0;

int offConfirmCounter = 0;

// configurable
unsigned long sensorReadInterval = 200;
unsigned long spinOffDelay = 2000;
int spinOffConfirmCount = 20;

void setupSensor() {

  pinMode(LDR_PIN, INPUT);
}

// Sample LDR long enough to survive wash-LED blink OFF gaps.
// Any light above threshold => still washing (NodeMCU-only restart).
// No light for the full window => machine idle (likely outage reset).
// Window matches runtime spin-off debounce: spinOffDelay + confirm samples.
bool observeWashLightOnBoot() {

  // How long to watch in total (must exceed a normal blink OFF period)
  const unsigned long observeMs =
      spinOffDelay + (unsigned long)spinOffConfirmCount * sensorReadInterval;
  // How often to read A0 during that window
  const unsigned long sampleInterval = sensorReadInterval;

  unsigned long start = millis();

  Serial.print("Boot wash observe: sampling LDR for ");
  Serial.print(observeMs);
  Serial.println(" ms (blink-safe)...");

  while (millis() - start < observeMs) {

    int sensorValue = analogRead(LDR_PIN);

    if (sensorValue > config.sensor_min_value) {
      Serial.print("Boot wash observe: light detected (");
      Serial.print(sensorValue);
      Serial.println(") - still washing");
      return true;
    }

    delay(sampleInterval);
    checkFactoryReset();
    yield();
  }

  Serial.println("Boot wash observe: no light - treating as outage/idle");
  return false;
}

void handleSpinSensor() {

  if (millis() - sensorReadTimer < sensorReadInterval) {
    return;
  }

  sensorReadTimer = millis();

  int sensorValue = analogRead(LDR_PIN);

  // Serial.print("LDR Value: ");
  // Serial.print(sensorValue);

  if (spinActive) {
    // Serial.println("SPIN ON");
  } else {
    // Serial.println("SPIN OFF");
  }

  // bool lightDetected = (
  //   sensorValue >= config.sensor_min_value &&
  //   sensorValue <= config.sensor_max_value
  // );

  bool lightDetected = (
    sensorValue > config.sensor_min_value
  );

  // =====================================================
  // LIGHT DETECTED
  // =====================================================

  if (lightDetected) {

    lastLightSeen = millis();

    offConfirmCounter = 0;

    currentLightDetected = true;

    if (!spinActive) {

      spinActive = true;
      spinStatusChanged = true;

      Serial.println("SPIN STARTED");
    }

    return;
  }

  // =====================================================
  // NO LIGHT DETECTED
  // =====================================================

  if (spinActive) {

    // allow blinking LED
    if (millis() - lastLightSeen > spinOffDelay) {

      offConfirmCounter++;

      Serial.print("Spin OFF confirm count: ");
      Serial.println(offConfirmCounter);

      if (offConfirmCounter >= spinOffConfirmCount) {

        spinActive = false;
        spinStatusChanged = true;

        offConfirmCounter = 0;

        Serial.println("SPIN STOPPED");
      }
    }
  }
}