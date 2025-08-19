<img width="1015" height="777" alt="Снимок экрана 2025-08-19 в 16 09 36" src="https://github.com/user-attachments/assets/2f448850-9948-44c6-87b2-165aa5d0c00d" />

| Supported Targets | ESP32 | ESP32-C2 | ESP32-C3 | ESP32-C5 | ESP32-C6 | ESP32-C61 | ESP32-H2 | ESP32-P4 | ESP32-S2 | ESP32-S3 |
| ----------------- | ----- | -------- | -------- | -------- | -------- | --------- | -------- | -------- | -------- | -------- |

# MAP-MQTT application

This is a proof-of-concept integration of the MicroArt MAPSin inverter with Home Assistant, using an ESP32 equipped with an RS232 extension module. The ESP32 communicates with the inverter via an RS232 serial connection, implementing the basic MicroArt communication protocol. Sensor data is then published to a MQTT broker over Wi-Fi to update device states. The project leverages MQTT Discovery to enable automatic integration with Home Assistant, eliminating the need for manual configuration. Devices are discovered using the topic format: homeassistant/microart/$MAPID/config.

The implementation follows a simple workflow: retrieve data from the MAPSin inverter’s memory, parse it into a structured format for key parameters (e.g., battery voltage, current), register the inverter’s sensors via MQTT, and publish updates to the broker. Certain data structures and code segments were generated with the help of Qwen3, and are believed to be correct and suitable for use.

It uses ESP-MQTT library which implements mqtt client to connect to mqtt broker.
It uses modified maplib_io.c from github.
## How to use example

### Hardware Required

This example can be executed on any ESP32 board, also  RS232 to ttl extension is needed. +MAPSin by microart and a node with MQTT broker and HA.
MAPSin Inverter → RS232 wire → RS232 Serial to TTL → ESP32 → Wifi router → node with MQTT Broker and Home Assistant

### Configure the project

* Open the project configuration menu (`idf.py menuconfig`)
* Configure Wi-Fi or Ethernet under "Example Connection Configuration" menu. See "Establishing Wi-Fi or Ethernet Connection" section in [examples/protocols/README.md](../../README.md) for more details.
* Configure MQTT broker, UART number, RS232 pins and baud rate under "MAP_mqtt Configuration" 

### Build and Flash

Build the project and flash it to the board, then run monitor tool to view serial output:

```
idf.py -p PORT flash monitor
```

(To exit the serial monitor, type ``Ctrl-]``.)

See the Getting Started Guide for full steps to configure and use ESP-IDF to build projects.

## ESP32 console output

```
I (4218) example_connect: Got IPv4 event: Interface "example_netif_sta" address: 192.168.2.130
I (4218) example_common: Connected to example_netif_sta
I (4228) example_common: - IPv4 address: 192.168.2.130,
I (4238) map_serial: byte 72 sent r
I (4248) map_serial: byte 00 sent 
I (4248) map_serial: byte 04 sent 
I (4258) map_serial: byte 00 sent 
I (4268) map_serial: byte 8a sent �
I (4278) map_serial: byte 0a sent 

I (4278) map_serial: Got error 6
I (4278) map_serial: Read map state failed fffffdfa
I (7288) map_serial: byte 72 sent r
I (7298) map_serial: byte 00 sent 
I (7308) map_serial: byte 04 sent 
I (7308) map_serial: byte 00 sent 
I (7318) map_serial: byte 8a sent �
I (7328) map_serial: byte 0a sent 

I (7328) map_serial: Got answer len 1
I (7328) map_serial: Read map state success 00000003
I (10338) map_serial: byte 72 sent r
I (10348) map_serial: byte ff sent �
I (10358) map_serial: byte 04 sent 
I (10358) map_serial: byte 00 sent 
I (10368) map_serial: byte 8b sent �
I (10378) map_serial: byte 0a sent
....
I (11428) MQTT_HA: Sending device discovery to homeassistant/device/map0xdead001/config
I (11428) MQTT_HA: Discovery payload: {
  "dev": {
    "ids": "map0xdead001",
    "mf": "MicroArt",
    "mdl": "MAPInvertor",
    "name": "MAPInv",
    "sw": "1.0"
  },
  "o": {
    "name": "ESP32 MAP MQTT Integration",
    "sw": "1.0",
    "url": "https://github.com/yourname/esp32-map-mqtt"
  },
  "cmps": {
    "battery_voltage": {
      "p": "sensor",
      "device_class": "voltage",
      "unit_of_measurement": "V",
      "unique_id": "map0xdead001battery_voltage",
      "state_topic": "microart/map0xdead001battery_voltage/state",
      "name": "Battery Voltage"
    },
    "battery_current": {
      "p": "sensor",
      "device_class": "current",
      "unit_of_measurement": "A",
      "unique_id": "map0xdead001battery_current",
      "state_topic": "microart/map0xdead001battery_current/state",
      "name": "Battery Current"
    },
...
I (11898) MQTT_HA: Discovery result: 0
I (11898) MQTT_HA: Sending '26.70' to microart/map0xdead001battery_voltage/state
I (11898) MQTT_HA: Result: 0
I (11898) MQTT_HA: Sending '0.00' to microart/map0xdead001battery_current/state
I (11908) MQTT_HA: Result: 0
I (11908) MQTT_HA: Sending '0' to microart/map0xdead001load_power/state
I (11918) MQTT_HA: Result: 0
```
