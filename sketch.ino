#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

const char* SSID   = "Wokwi-GUEST";
const char* PASS   = "";
const char* BROKER = "broker.hivemq.com";
const char* TOPIC  = "pradeepraj/iot-task03/readings";
const int DHT_PIN  = 15;
const int BUF_SIZE = 50;

struct Reading { uint32_t seq; uint32_t ms; float t; float h; };
Reading buf[BUF_SIZE];           // ring buffer
int head = 0, count = 0;         // head = oldest reading

WiFiClient net;
PubSubClient mqtt(net);
DHT dht(DHT_PIN, DHT22);

uint32_t seq = 0;
uint32_t lastRead = 0, lastWifi = 0, lastMqtt = 0, lastSend = 0;
bool netBlocked = false;         // test switch to force offline

void addReading() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    Serial.println("Sensor read failed");
    return;
  }
  if (count == BUF_SIZE) {       // full: drop the oldest
    head = (head + 1) % BUF_SIZE;
    count--;
  }
  buf[(head + count) % BUF_SIZE] = {++seq, millis(), t, h};
  count++;
  Serial.printf("Read #%u  T=%.1f H=%.1f  buffered=%d\n", seq, t, h, count);
}

void keepConnected() {
  if (netBlocked) return;
  uint32_t now = millis();
  if (WiFi.status() != WL_CONNECTED) {
    if (now - lastWifi >= 8000) {
      lastWifi = now;
      Serial.println("WiFi connecting...");
      WiFi.disconnect();
      WiFi.begin(SSID, PASS, 6);
    }
    return;
  }
  if (!mqtt.connected() && now - lastMqtt >= 3000) {
    lastMqtt = now;
    String id = "esp32-" + String((uint32_t)esp_random(), HEX);
    Serial.println(mqtt.connect(id.c_str()) ? "MQTT connected" : "MQTT failed, will retry");
  }
}

void sendBuffered() {
  if (count == 0 || !mqtt.connected() || millis() - lastSend < 200) return;
  lastSend = millis();
  Reading r = buf[head];
  char msg[128];
  snprintf(msg, sizeof(msg), "{\"seq\":%u,\"uptime_ms\":%u,\"temp\":%.1f,\"hum\":%.1f}",
           r.seq, r.ms, r.t, r.h);
  if (mqtt.publish(TOPIC, msg)) {  // remove only if the send worked
    head = (head + 1) % BUF_SIZE;
    count--;
    Serial.printf("Sent %s  left=%d\n", msg, count);
  }
}

void checkSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'o') {
    netBlocked = true;
    mqtt.disconnect();
    WiFi.disconnect();
    Serial.println("--- OFFLINE (test) ---");
  } else if (c == 'r') {
    netBlocked = false;
    Serial.println("--- NETWORK RESTORED ---");
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  mqtt.setServer(BROKER, 1883);
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASS, 6);
  lastWifi = millis();
}

void loop() {
  checkSerial();
  keepConnected();
  mqtt.loop();
  if (millis() - lastRead >= 3000) {
    lastRead = millis();
    addReading();
  }
  sendBuffered();
}