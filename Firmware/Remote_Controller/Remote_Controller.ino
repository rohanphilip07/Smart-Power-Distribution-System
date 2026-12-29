#include <WiFi.h>
#include <esp_now.h>

// GPIO assignments
const int loadLED = 13;
const int transmitLED = 25;
const int errorLED = 26;

// Main ESP32 MAC address
uint8_t mainAddress[] = {
  0x28, 0x05, 0xA5, 0x0B, 0x3D, 0x50
};

// Wireless status packet
struct ZoneData {
  uint8_t zone;
  bool online;
};

// Wireless command packet
struct CommandData {
  uint8_t zone;
  bool shutdown;
};

// Remote controller states
volatile bool zoneOnline = true;
volatile bool commandReceived = false;

unsigned long lastTransmission = 0;
unsigned long blinkStart = 0;

bool blinking = false;
bool wirelessReady = false;

// Receive commands from main controller
void onReceive(const esp_now_recv_info_t *info,
               const uint8_t *incomingData,
               int len) {

  if (memcmp(info->src_addr, mainAddress, 6) != 0)
    return;

  if (len != sizeof(CommandData))
    return;

  CommandData command;
  memcpy(&command, incomingData, sizeof(command));

  if (command.zone == 3) {
    zoneOnline = !command.shutdown;
    commandReceived = true;
  }
}

// Transmit Zone 3 status
void sendStatus() {

  ZoneData data;
  data.zone = 3;
  data.online = zoneOnline;

  esp_err_t result = esp_now_send(
    mainAddress,
    (uint8_t *)&data,
    sizeof(data)
  );

  if (result == ESP_OK) {

    digitalWrite(transmitLED, HIGH);
    digitalWrite(errorLED, LOW);

    blinkStart = millis();
    blinking = true;

    Serial.print("ZONE 3 STATUS QUEUED: ");
    Serial.println(
      zoneOnline ? "ONLINE" : "ISOLATED"
    );

  } else {

    digitalWrite(errorLED, HIGH);
    Serial.println("TRANSMISSION QUEUE ERROR");
  }
}

void setup() {

  Serial.begin(115200);

  // Configure GPIO pins
  pinMode(loadLED, OUTPUT);
  pinMode(transmitLED, OUTPUT);
  pinMode(errorLED, OUTPUT);

  // Initial LED states
  digitalWrite(loadLED, HIGH);
  digitalWrite(transmitLED, LOW);
  digitalWrite(errorLED, LOW);

  // Initialize Wi-Fi station mode
  WiFi.mode(WIFI_STA);

  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {

    digitalWrite(errorLED, HIGH);
    Serial.println("ESP-NOW FAILED");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  // Register main controller as wireless peer
  esp_now_peer_info_t peerInfo = {};

  memcpy(peerInfo.peer_addr, mainAddress, 6);

  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {

    digitalWrite(errorLED, HIGH);
    Serial.println("PEER CONNECTION FAILED");
    return;
  }

  wirelessReady = true;

  Serial.println("ZONE 3 CONTROLLER READY");
}

void loop() {

  if (!wirelessReady)
    return;

  // Execute remote commands
  if (commandReceived) {

    commandReceived = false;

    digitalWrite(
      loadLED,
      zoneOnline ? HIGH : LOW
    );

    Serial.print("COMMAND EXECUTED: ");
    Serial.println(
      zoneOnline ? "RESTORED" : "ISOLATED"
    );

    sendStatus();
  }

  // Transmit periodic status packets
  if (millis() - lastTransmission >= 1000) {

    lastTransmission = millis();
    sendStatus();
  }

  // Reset transmission indicator
  if (blinking && millis() - blinkStart >= 100) {

    digitalWrite(transmitLED, LOW);
    blinking = false;
  }
}
