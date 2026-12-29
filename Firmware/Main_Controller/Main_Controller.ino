#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// GPIO assignments
const int zone1 = 13;
const int zone2 = 26;
const int powerLED = 25;
const int zone1Button = 32;
const int faultButton = 33;
const int voltagePin = 34;

// System states
bool zone1Online = true;
bool faultDetected = false;
bool oledReady = false;

// Button debouncing
bool lastButtonReading = HIGH;
bool stableButtonState = HIGH;
unsigned long lastDebounce = 0;
const unsigned long debounceDelay = 50;

unsigned long lastReading = 0;

// Remote ESP32 MAC address
uint8_t zone3Address[] = {
  0x28, 0x05, 0xA5, 0x0A, 0xC6, 0x80
};

// Wireless status packet
struct ZoneData {
  uint8_t zone;
  bool online;
};

bool zone3Online = false;
bool zone3Received = false;
unsigned long lastZone3Packet = 0;

portMUX_TYPE dataLock = portMUX_INITIALIZER_UNLOCKED;

// Receive remote controller status
void onReceive(const esp_now_recv_info_t *info,
               const uint8_t *incomingData,
               int len) {

  if (memcmp(info->src_addr, zone3Address, 6) != 0)
    return;

  if (len != sizeof(ZoneData))
    return;

  ZoneData data;
  memcpy(&data, incomingData, sizeof(data));

  if (data.zone == 3) {
    portENTER_CRITICAL(&dataLock);
    zone3Online = data.online;
    zone3Received = true;
    lastZone3Packet = millis();
    portEXIT_CRITICAL(&dataLock);
  }
}

void setup() {
  Serial.begin(115200);

  // Configure GPIO pins
  pinMode(zone1, OUTPUT);
  pinMode(zone2, OUTPUT);
  pinMode(powerLED, OUTPUT);

  pinMode(zone1Button, INPUT_PULLUP);
  pinMode(faultButton, INPUT_PULLUP);
  pinMode(voltagePin, INPUT);

  // Configure ADC
  analogReadResolution(12);
  analogSetPinAttenuation(voltagePin, ADC_11db);

  // Initial LED states
  digitalWrite(zone1, HIGH);
  digitalWrite(zone2, HIGH);
  digitalWrite(powerLED, HIGH);

  // Initialize OLED
  Wire.begin(27, 14);

  oledReady = display.begin(
    SSD1306_SWITCHCAPVCC, 0x3C
  );

  // Initialize wireless communication
  WiFi.mode(WIFI_STA);

  if (esp_now_init() == ESP_OK) {
    esp_now_register_recv_cb(onReceive);
    Serial.println("ESP-NOW READY");
  } else {
    Serial.println("ESP-NOW FAILED");
  }

  Serial.println("SMART GRID ONLINE");
}

void loop() {

  // Zone 1: Manual load switching
  bool reading = digitalRead(zone1Button);

  if (reading != lastButtonReading) {
    lastDebounce = millis();
  }

  if (millis() - lastDebounce >= debounceDelay) {

    if (reading != stableButtonState) {

      stableButtonState = reading;

      if (stableButtonState == LOW) {

        zone1Online = !zone1Online;

        digitalWrite(zone1,
                     zone1Online ? HIGH : LOW);

        Serial.print("ZONE 1: ");
        Serial.println(
          zone1Online ? "RESTORED" : "ISOLATED"
        );
      }
    }
  }

  lastButtonReading = reading;

  // Zone 2: Simulated fault protection
  if (digitalRead(faultButton) == LOW &&
      !faultDetected) {

    faultDetected = true;
    digitalWrite(zone2, LOW);

    Serial.println("FAULT DETECTED!");
    Serial.println("ZONE 2 ISOLATED!");
  }

  // Update monitoring dashboard
  if (millis() - lastReading >= 1000) {

    lastReading = millis();

    bool remoteOnline;
    bool received;
    unsigned long packetTime;

    portENTER_CRITICAL(&dataLock);
    remoteOnline = zone3Online;
    received = zone3Received;
    packetTime = lastZone3Packet;
    portEXIT_CRITICAL(&dataLock);

    // Detect remote communication loss
    bool connected = received &&
      (millis() - packetTime < 3500);

    const char* zone3Status = !connected
      ? "OFFLINE"
      : (remoteOnline ? "ONLINE" : "ISOLATED");

    // Voltage monitoring
    float adcVoltage =
      analogReadMilliVolts(voltagePin) / 1000.0;

    float zoneVoltage = adcVoltage * 2.0;

    // Serial monitoring
    Serial.println("======================");
    Serial.println("SMART POWER SYSTEM");

    Serial.print("Voltage: ");
    Serial.print(zoneVoltage, 2);
    Serial.println(" V");

    Serial.print("Zone 1: ");
    Serial.println(
      zone1Online ? "ONLINE" : "ISOLATED"
    );

    Serial.print("Zone 2: ");
    Serial.println(
      faultDetected ? "ISOLATED" : "ONLINE"
    );

    Serial.print("Zone 3: ");
    Serial.println(zone3Status);

    Serial.print("Fault: ");
    Serial.println(
      faultDetected ? "ACTIVE" : "NORMAL"
    );

    // OLED dashboard
    if (oledReady) {

      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);

      display.setCursor(0, 0);
      display.println("SMART POWER SYSTEM");

      display.drawLine(0, 10, 127, 10,
                       SSD1306_WHITE);

      display.setCursor(0, 14);
      display.print("VOLTAGE: ");
      display.print(zoneVoltage, 2);
      display.println(" V");

      display.setCursor(0, 24);
      display.print("ZONE 1: ");
      display.println(
        zone1Online ? "ONLINE" : "ISOLATED"
      );

      display.setCursor(0, 34);
      display.print("ZONE 2: ");
      display.println(
        faultDetected ? "ISOLATED" : "ONLINE"
      );

      display.setCursor(0, 44);
      display.print("ZONE 3: ");
      display.println(zone3Status);

      display.setCursor(0, 54);
      display.print("FAULT: ");
      display.println(
        faultDetected ? "ACTIVE" : "NORMAL"
      );

      display.display();
    }
  }
}
