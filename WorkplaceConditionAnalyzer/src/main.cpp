#include <Arduino.h>
#include <WiFi.h>
#include "secrets.hh"

// Assign the pin number for the DHT22 sensor

const uint8_t DHT22_PIN = 14;
/**
 * Measures the duration of a pulse on a specified pin.
 * @param pin The pin number to read the pulse from.
 * @param state The state of the pulse to measure (HIGH or LOW).
 * @param timeout The maximum time to wait for the pulse in microseconds.
 * @return The duration of the pulse in microseconds, or 0 if a timeout occurs
 */

uint32_t MeasurePulse(uint8_t pin, uint8_t state, uint32_t timeout) {
  uint32_t startTime = micros();
  while (digitalRead(pin) != state) {
    if (micros() - startTime > timeout) {
      return 0; // Timeout
    }
  }

  uint32_t pulseStart = micros();
  while (digitalRead(pin) == state) {
    if (micros() - pulseStart > timeout) {
      return 0; // Timeout
    }
  }
  return micros() - pulseStart;
}

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WiFi_SSID, WiFi_Password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi connected.");
}

void loop() {
  
  // Set the DHT22 sensor pin to OUTPUT mode, to send start signal to the sensor.
  pinMode(DHT22_PIN, OUTPUT);

  // Set the DHT22 sensor pin to LOW for 1 millisecond as a start signal to the sensor, then set it back to HIGH.
  digitalWrite(DHT22_PIN, LOW);

  delay(1);

  pinMode(DHT22_PIN, INPUT);

  delayMicroseconds(7); // Wait for 7 microseconds before reading the response from the sensor.
  // Set the DHT22 sensor pin to INPUT mode to read the data from the sensor.


  uint32_t responseLow = MeasurePulse(DHT22_PIN, LOW, 4000);
  uint32_t responseHigh = MeasurePulse(DHT22_PIN, HIGH, 4000);


  // Data from DHT22 comes in 5 byte packets, each byte is sent as a series of 40 bits.
  // The first two bytes are the humidity data, the next two bytes are the temperature data, and the last byte is a checksum.
  // 5-byte array, where each byte represents 8 bits of data.

  uint8_t data[5] = {0};

  if (responseLow == 0 || responseHigh == 0) {
    Serial.println("Error: No response from DHT22.");
    delay(2500);
    return;
  }
  
  // Implementation for reading bits from DHT22 sensor

  for (uint8_t bit = 0; bit < 40; bit++) {

    uint32_t pulseLow = MeasurePulse(DHT22_PIN, LOW, 5000);
    uint32_t pulseHigh = MeasurePulse(DHT22_PIN, HIGH, 5000);
    
    if (pulseLow == 0 || pulseHigh == 0) {
      Serial.println("Error: Timeout while reading data from DHT22.");
    }
    
    // PulseLow is approximately 50 microseconds for each bit, while PulseHigh is approximately 26-28 microseconds for a '0' bit and 70 microseconds for a '1' bit.

    data[bit / 8] <<= 1;

    if (pulseHigh > 50) {
      data[bit / 8] += 1;
    }

  }

  // Combine the two bytes of humidity and temperature data into 16-bit values.
  uint16_t humidityRaw = data[0] << 8 | data[1];
  uint16_t temperatureRaw = data[2] << 8 | data[3];

  // Calculate the actual humidity and temperature values.
  float humidity = humidityRaw / 10.0;
  float temperature = temperatureRaw / 10.0;

  // Extract the checksum from the last byte of data.
  uint8_t checksum = data[4];

  uint8_t calculatedChecksum = (data[0] + data[1] + data[2] + data[3]);

  // Verify the checksum.

  if (checksum != calculatedChecksum) {
    Serial.println("Error: Checksum mismatch.");
    return;
  }

  // If everything is successful, print the humidity and temperature values to the Serial Monitor.
  Serial.print("Room Humidity: ");
  Serial.print(humidity);
  Serial.print("%, Room Temperature: ");
  Serial.print(temperature);
  Serial.println("°C");

  delay(2500); // Module requires a delay of at least 2 seconds between readings, so we wait for 2.5 seconds before taking the next reading.

 
}




