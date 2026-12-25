#define BLYNK_TEMPLATE_ID "TMPL3FHYmyRPp"
#define BLYNK_TEMPLATE_NAME "Motor Protection System"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <time.h>

// Credentials
char auth[] = "kNH6ovn48VJ418gL3VoVQMTtP-TN5xCs";
char ssid[] = "Starlance";
char pass[] = "cuba2837";

// Pins
#define RELAY 25
#define LED 26
#define BUZZER 27

// Thresholds
float maxCurrent = 3.5;
float maxTemp = 60.0;
float maxVolt = 20.0;
float minVolt = 5.0;

// Manual input
float current = 0;
float temperature = 0;
float voltage = 0;

String lastFault = "";

BlynkTimer timer;

// 🔥 Get Time
String getTimeStamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "Time N/A";
  }
  char buffer[20];
  strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeinfo);
  return String(buffer);
}

// 🔹 Read input
void readInput() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');

    float c, t, v;
    if (sscanf(input.c_str(), "%f %f %f", &c, &t, &v) == 3) {
      current = c;
      temperature = t;
      voltage = v;
      Serial.println("✅ Input Updated");
    } else {
      Serial.println("❌ Format: current temp voltage");
    }
  }
}

// 🔹 Main logic
void processData() {

  String fault = "NORMAL";
  String reason = "";
  String affected = "";

  if (current == 0 && voltage == 0) {
    fault = "NO SIGNAL";
    reason = "No input";
    affected = "Monitoring System";
  }
  else if (current > maxCurrent) {
    fault = "OVERCURRENT";
    reason = "Overload";
    affected = "Motor Windings";
  }
  else if (temperature > maxTemp) {
    fault = "OVERHEAT";
    reason = "High Temp";
    affected = "Motor Insulation";
  }
  else if (voltage > maxVolt) {
    fault = "OVERVOLTAGE";
    reason = "High Supply";
    affected = "Motor Insulation";
  }
  else if (voltage < minVolt) {
    fault = "UNDERVOLTAGE";
    reason = "Low Supply";
    affected = "Motor Efficiency";
  }

  // Control
  if (fault != "NORMAL") {
    digitalWrite(RELAY, LOW);
    digitalWrite(LED, HIGH);
    digitalWrite(BUZZER, HIGH);
  } else {
    digitalWrite(RELAY, HIGH);
    digitalWrite(LED, LOW);
    digitalWrite(BUZZER, LOW);
  }

  // Serial
  Serial.println("====================================");
  Serial.print("Current: "); Serial.println(current);
  Serial.print("Temp: "); Serial.println(temperature);
  Serial.print("Voltage: "); Serial.println(voltage);
  Serial.print("Fault: "); Serial.println(fault);
  Serial.println("====================================\n");

  // Blynk update
  Blynk.virtualWrite(V0, voltage);
  Blynk.virtualWrite(V1, temperature);
  Blynk.virtualWrite(V2, current);
  Blynk.virtualWrite(V3, fault);
  Blynk.virtualWrite(V4, reason);
  Blynk.virtualWrite(V5, affected);

  // 🔥 HISTORY + NOTIFICATION FIX
  if (fault != lastFault && fault != "NORMAL") {

    String logMsg = getTimeStamp() + " -> " + fault;

    Serial.println("🚨 EVENT TRIGGERED: " + logMsg);

    // Send to terminal
    Blynk.virtualWrite(V6, logMsg);

    // Send notification
    Blynk.logEvent("motor_fault", logMsg);

    lastFault = fault;
  }

  // Reset when normal
  if (fault == "NORMAL") {
    lastFault = "";
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY, OUTPUT);
  pinMode(LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(RELAY, HIGH);

  Blynk.begin(auth, ssid, pass);

  configTime(0, 0, "pool.ntp.org");

  timer.setInterval(500L, readInput);
  timer.setInterval(1000L, processData);

  Serial.println("Enter: current temp voltage");
}

void loop() {
  Blynk.run();
  timer.run();
}