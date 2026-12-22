# Task 04: Network-connected device

ESP32 reads a DHT22 and publishes JSON over MQTT, and copes with the network dropping.

## Features
- Publishes to `broker.hivemq.com`, topic `pradeepraj/iot-task03/readings`
- Automatic WiFi and MQTT reconnect, timed with `millis()`
- 50-reading ring buffer while offline, sent oldest first after reconnecting

## How to run
1. Create an ESP32 project on wokwi.com.
2. Add `sketch.ino`, `diagram.json` and `libraries.txt`, then start the simulation.
3. Subscribe to the topic using the HiveMQ web client.
4. In the Serial Monitor, send `o` to go offline and `r` to restore.

## Decisions and limits
- A reading is read every 3 s, so the buffer covers about 150 s. When full, the oldest is dropped.
- The buffer is in RAM, so a reset clears it.
- MQTT publishing here is QoS 0: a message can be lost if the link fails silently.
- The broker is public, so no private data is sent.

## Evidence
Serial log: offline, buffering, reconnect, then buffered readings sent in order.

![Offline, reconnect and resend](Screenshot%202026-12-22%20114524.png)

Serial log a minute later: buffer drained (`left=0`), live readings flowing.

![Back to normal](Screenshot%202026-12-22%20114720.png)

HiveMQ web client receiving the readings on the topic.

![MQTT messages arriving](Screenshot%202026-12-22%20114801.png)
