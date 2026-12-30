#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// PIN ASSIGNMENTS
const int zone1LED = 13;
const int powerLED = 25;
const int zone2LED = 26;

const int zone1Button = 32;
const int zone2Button = 33;

// COM4 MAC ADDRESS
uint8_t remoteMAC[] = {
  0x28, 0x05, 0xA5, 0x0A, 0xC6, 0x80
};

// WIRELESS PACKET
struct SystemPacket {
  uint8_t sender;
  uint8_t zone1;
  uint8_t zone2;
};

// SYSTEM STATUS
bool zone1Online = true;
bool zone2Fault = false;

bool oledReady = false;
bool wirelessReady = false;
bool recoveryPress = false;

volatile bool remoteSeen = false;
volatile unsigned long lastRemote = 0;

unsigned long pressStart = 0;
unsigned long lastSend = 0;
unsigned long lastDisplay = 0;

// BUTTON DEBOUNCING
struct Button {
  int pin;
  bool stableState;
  bool lastReading;
  unsigned long changedAt;
};

Button button1 = {32, HIGH, HIGH, 0};
Button button2 = {33, HIGH, HIGH, 0};

bool updateButton(Button &button) {

  bool reading = digitalRead(button.pin);

  if (reading != button.lastReading) {
    button.changedAt = millis();
    button.lastReading = reading;
  }

  if (millis() - button.changedAt >= 40) {

    if (reading != button.stableState) {
      button.stableState = reading;
      return reading == LOW;
    }
  }

  return false;
}

// RECEIVE COM4 HEARTBEAT
void onReceive(const esp_now_recv_info_t *info,
               const uint8_t *data, int len) {

  if (len != sizeof(SystemPacket)) return;

  if (memcmp(info->src_addr, remoteMAC, 6) != 0)
    return;

  SystemPacket packet;
  memcpy(&packet, data, sizeof(packet));

  if (packet.sender == 4) {
    lastRemote = millis();
    remoteSeen = true;
  }
}

void setup() {

  Serial.begin(115200);

  // INITIALIZE ALL THREE LEDS
  pinMode(zone1LED, OUTPUT);
  pinMode(powerLED, OUTPUT);
  pinMode(zone2LED, OUTPUT);

  digitalWrite(zone1LED, HIGH);
  digitalWrite(powerLED, HIGH);
  digitalWrite(zone2LED, HIGH);

  // INITIALIZE BUTTONS
  pinMode(zone1Button, INPUT_PULLUP);
  pinMode(zone2Button, INPUT_PULLUP);

  // OLED INITIALIZATION
  Wire.begin(27, 14);

  oledReady = display.begin(
    SSD1306_SWITCHCAPVCC, 0x3C
  );

  if (oledReady) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
  }

  // WIRELESS INITIALIZATION
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.setSleep(false);

  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  Serial.print("MAIN MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() == ESP_OK) {

    esp_now_register_recv_cb(onReceive);

    esp_now_peer_info_t peer = {};

    memcpy(peer.peer_addr, remoteMAC, 6);

    peer.channel = 1;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;

    wirelessReady = esp_now_add_peer(&peer) == ESP_OK;
  }

  Serial.println(wirelessReady ?
                 "WIRELESS READY" :
                 "WIRELESS FAILED");

  Serial.println("SYSTEM ONLINE");
}

void loop() {

  // =================================
  // D25: PERMANENT POWER INDICATOR
  // =================================

  digitalWrite(powerLED, HIGH);

  // =================================
  // ZONE 1: MANUAL LOAD CONTROL
  // =================================

  if (updateButton(button1)) {

    zone1Online = !zone1Online;

    Serial.println(zone1Online ?
                   "ZONE 1 RESTORED" :
                   "ZONE 1 ISOLATED");
  }

  // =================================
  // ZONE 2: FAULT PROTECTION
  // =================================

  if (updateButton(button2)) {

    pressStart = millis();
    recoveryPress = zone2Fault;

    if (!zone2Fault) {

      zone2Fault = true;

      Serial.println("FAULT DETECTED");
      Serial.println("ZONE 2 ISOLATED");
    }
  }

  // HOLD FOR 3 SECONDS TO RESTORE

  if (button2.stableState == LOW &&
      recoveryPress &&
      zone2Fault &&
      millis() - pressStart >= 3000) {

    zone2Fault = false;
    recoveryPress = false;

    Serial.println("FAULT CLEARED");
    Serial.println("ZONE 2 RESTORED");
  }

  if (button2.stableState == HIGH) {
    recoveryPress = false;
  }

  // UPDATE ZONE LEDS

  digitalWrite(zone1LED,
               zone1Online ? HIGH : LOW);

  digitalWrite(zone2LED,
               zone2Fault ? LOW : HIGH);

  // =================================
  // SEND STATUS TO COM4
  // =================================

  if (wirelessReady &&
      millis() - lastSend >= 500) {

    lastSend = millis();

    SystemPacket packet;

    packet.sender = 3;
    packet.zone1 = zone1Online;
    packet.zone2 = zone2Fault;

    esp_err_t result = esp_now_send(
      remoteMAC,
      (uint8_t *)&packet,
      sizeof(packet)
    );

    if (result != ESP_OK) {
      Serial.print("SEND ERROR: ");
      Serial.println(result);
    }
  }

  // =================================
  // ZONE 3: WIRELESS MONITORING
  // =================================

  bool zone3Online =
    remoteSeen &&
    millis() - lastRemote < 3500;

  // =================================
  // OLED DISPLAY
  // =================================

  if (oledReady &&
      millis() - lastDisplay >= 250) {

    lastDisplay = millis();

    display.clearDisplay();
    display.setCursor(0, 0);

    display.println("SMART POWER SYSTEM");
    display.println("---------------------");

    display.print("ZONE 1: ");
    display.println(zone1Online ?
                    "ONLINE" : "ISOLATED");

    display.print("ZONE 2: ");
    display.println(zone2Fault ?
                    "ISOLATED" : "ONLINE");

    display.print("ZONE 3: ");
    display.println(zone3Online ?
                    "ONLINE" : "OFFLINE");

    display.println();

    display.print("FAULT: ");
    display.println(zone2Fault ?
                    "ACTIVE" : "NORMAL");

    display.display();
  }

  delay(10);
}
