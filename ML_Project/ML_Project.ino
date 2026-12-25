// ==========================
// VIBRATION SENSOR WITH ESP32
// ==========================

// Pin where vibration sensor is connected
#define VIB_PIN 34   // Use GPIO 34 (ADC pin)

void setup() {
  Serial.begin(115200);   // Start serial communication
  delay(1000);

  Serial.println("Vibration Sensor Test Started...");
}

void loop() {

  // Read analog value from vibration sensor
  int vibrationValue = analogRead(VIB_PIN);

  // Print value
  Serial.print("Vibration Value: ");
  Serial.println(vibrationValue);

  delay(500);   // Read every 0.5 seconds
}