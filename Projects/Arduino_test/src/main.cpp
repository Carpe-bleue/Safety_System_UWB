#include <Arduino.h>
#include <SoftwareSerial.h>

// HC-SR04 Ultrasonic Sensor
#define TRIG_PIN 4
#define ECHO_PIN 5

// SoftwareSerial for Zigbee (DO NOT use pins 0 or 1)
SoftwareSerial zigbee(10, 11);  // RX=10, TX=11

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Serial.begin(9600);      // USB Serial → for debugging on PC
  zigbee.begin(9600);      // Change to your Zigbee baud rate if different (common: 9600 or 38400)

  delay(1000);
  
  Serial.println("HC-SR04 + Zigbee Ready");
  zigbee.println("Ready");
}

void loop() {
  // Trigger ultrasonic sensor
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  float duration = pulseIn(ECHO_PIN, HIGH);
  float distance = duration * 0.0343 / 2.0;

  // Print to Serial Monitor (debug)
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Send to Zigbee module
  zigbee.print("Distance: ");
  zigbee.print(distance);
  zigbee.println(" cm");

  delay(1000);
}