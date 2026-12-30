#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const int LED1 = 13;
const int LED2 = 25;
const int LED3 = 26;

uint8_t mainMAC[] = {
  0x28, 0x05, 0xA5, 0x0B, 0x3D, 0x50
};

struct SystemPacket {
  uint8_t sender;
  uint8_t zone1;
  uint8_t zone2;
};

volatile bool zone1Isolated = false;
volatile bool zone2Fault = false;

volatile bool mainSeen = false;
volatile unsigned long lastMain = 0;

unsigned long lastSend = 0;
unsigned long lastPrint = 0;

bool wirelessReady = false;

void onReceive(const esp_now_recv_info_t *info,
               const uint8_t *data, int len) {

  if (len != sizeof(SystemPacket)) return;
  if (memcmp(info->src_addr, mainMAC, 6) != 0) return;

  SystemPacket packet;
  memcpy(&packet, data, sizeof(packet));

  if (packet.sender != 3) return;
  if (packet.zone1 > 1 || packet.zone2 > 1) return;

  zone1Isolated = !packet.zone1;
  zone2Fault = packet.zone2;

  lastMain = millis();
  mainSeen = true;
}

void setup() {

  Serial.begin(115200);

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);

  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);
  digitalWrite(LED3, HIGH);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.setSleep(false);

  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  Serial.print("REMOTE MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW FAILED");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  esp_now_peer_info_t peer = {};

  memcpy(peer.peer_addr, mainMAC, 6);

  peer.channel = 1;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;

  wirelessReady = esp_now_add_peer(&peer) == ESP_OK;

  Serial.println(wirelessReady ?
                 "REMOTE CONTROLLER READY" :
                 "PEER FAILED");
}

void loop() {

  // SEND HEARTBEAT TO COM3

  if (wirelessReady &&
      millis() - lastSend >= 500) {

    lastSend = millis();

    SystemPacket packet;

    packet.sender = 4;
    packet.zone1 = 0;
    packet.zone2 = 0;

    esp_err_t result = esp_now_send(
      mainMAC,
      (uint8_t *)&packet,
      sizeof(packet)
    );

    if (result != ESP_OK) {
      Serial.print("SEND ERROR: ");
      Serial.println(result);
    }
  }

  // CHECK CONNECTION

  bool connected =
    mainSeen &&
    millis() - lastMain < 3500;

  // CONTROL ALARM LEDS

  if (connected) {

    digitalWrite(LED1, zone1Isolated);
    digitalWrite(LED2, zone2Fault);
    digitalWrite(LED3, LOW);

  } else {

    digitalWrite(LED1, LOW);
    digitalWrite(LED2, LOW);
    digitalWrite(LED3, HIGH);
  }

  // SERIAL MONITOR

  if (millis() - lastPrint >= 1000) {

    lastPrint = millis();

    Serial.println("--------------------");

    Serial.print("Connection: ");
    Serial.println(connected ?
                   "CONNECTED" : "LOST");

    Serial.print("Zone 1: ");
    Serial.println(!connected ? "UNKNOWN" :
                   zone1Isolated ? "ISOLATED" : "ONLINE");

    Serial.print("Zone 2: ");
    Serial.println(!connected ? "UNKNOWN" :
                   zone2Fault ? "FAULT" : "ONLINE");
  }

  delay(20);
}
