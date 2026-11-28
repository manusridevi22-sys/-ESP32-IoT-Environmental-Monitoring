# -ESP32-IoT-Environmental-Monitoring
ESP32-based IoT environmental monitoring using DHT22 and MQTT with offline buffering and automatic reconnection
# ESP32-Based Smart IoT Environmental Monitoring System Using MQTT

## 1. Project Overview

This project is an IoT-based environmental monitoring system developed using an ESP32 microcontroller and a DHT22 temperature and humidity sensor.

The system collects environmental readings and publishes them to an MQTT broker using Wi-Fi.

It also includes automatic network reconnection and offline data buffering to prevent readings from being lost during temporary network failures.

## 2. Objectives

- Monitor temperature and humidity.
- Transmit sensor readings through Wi-Fi.
- Publish sensor data using MQTT.
- Automatically reconnect when the network connection is lost.
- Store sensor readings temporarily during offline conditions.
- Publish buffered readings after reconnection.

## 3. Components Used

| Component | Purpose |
|---|---|
| ESP32 | Main microcontroller |
| DHT22 | Temperature and humidity sensor |
| Wi-Fi | Wireless communication |
| HiveMQ MQTT Broker | Message transmission |
| Wokwi | Circuit simulation |

## 4. Circuit Connections

| DHT22 Pin | ESP32 Pin |
|---|---|
| VCC | 3V3 |
| SDA (DATA) | GPIO 15 |
| GND | GND |

## 5. Software and Libraries

- Arduino C++
- WiFi.h
- PubSubClient
- DHTesp.h
- Wokwi Simulator

## 6. Working Principle

1. The ESP32 initializes the DHT22 sensor.
2. Temperature and humidity readings are collected every 3 seconds.
3. The readings are stored in a temporary buffer.
4. When Wi-Fi and MQTT are connected, readings are published as JSON messages.
5. If the network becomes unavailable, readings remain in the buffer.
6. The ESP32 periodically attempts to reconnect.
7. After reconnection, buffered readings are published in order.

## 7. MQTT Configuration

**Broker:** broker.hivemq.com

**Port:** 1883

**Topic:** amrita/ece/project03/temperature

**Message format:**

```json
{
  "id": 44,
  "temperature": 24.00,
  "humidity": 40.00
}
```

## 8. Offline Buffering

The project uses a circular buffer with a maximum capacity of 30 readings.

When the network is disconnected:
- Sensor readings continue to be collected.
- Readings are stored in RAM.
- If the buffer becomes full, the oldest reading is removed.

After reconnection, stored readings are published to the MQTT broker.

Note: Buffered readings are stored in RAM and are cleared if the ESP32 is restarted or loses power.

## 9. Testing and Results

The following tests were successfully performed:

- Normal Wi-Fi and MQTT communication.
- Temperature and humidity data publishing.
- Wi-Fi disconnection.
- Offline data storage.
- Automatic Wi-Fi and MQTT reconnection.
- Successful publishing of buffered readings after reconnection.
- MQTT message reception through the HiveMQ WebSocket client.

During testing, 10 buffered readings were successfully published after reconnection, and the remaining buffer count reached zero.

## 10. Conclusion

The project demonstrates reliable IoT communication using Wi-Fi and MQTT. The offline buffering and automatic reconnection mechanisms help maintain data delivery during temporary network interruptions.

The system was developed and tested using the Wokwi simulation environment.
