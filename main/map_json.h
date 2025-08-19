#ifndef MAP_JSON_H
#define MAP_JSON_H

#include <stddef.h> // Для size_t

#ifdef __cplusplus
extern "C" {
#endif

// Данные из JSON файла
extern const char map_json[];
extern const size_t map_json_len;

// Определение данных (включается один раз)
#ifndef map_json_IMPLEMENTATION
#define map_json_IMPLEMENTATION

const char map_json[] =
    "{\n  \"dev\": {\n    \"ids\": \"map0xdead001\",\n    \"mf\": \"MicroArt\",\n    \"mdl\": \"MAPInvertor\",\n    \"name\": \"MAPInv\",\n    \"sw\": \"1.0\"\n  },\n  \"o\": {\n    \"name\": \"ESP32 MAP MQTT Integration\",\n    \"sw\": \"1.0\",\n    \"url\": \"https://github.com/yourname/esp32-map-mqtt\"\n  },\n  \"cmps\": {\n    \"battery_voltage\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"voltage\",\n      \"unit_of_measurement\": \"V\",\n      \"unique_id\": \"map0xdead001battery_voltage\",\n      \"state_topic\": \"microart/map0xdead001battery_voltage/state\",\n      \"name\": \"Battery Voltage\"\n    },\n    \"battery_current\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"current\",\n      \"unit_of_measurement\": \"A\",\n      \"unique_id\": \"map0xdead001battery_current\",\n      \"state_topic\": \"microart/map0xdead001battery_current/state\",\n      \"name\": \"Battery Current\"\n    },\n    \"load_power\": " \
    "{\n      \"p\": \"sensor\",\n      \"device_class\": \"power\",\n      \"unit_of_measurement\": \"W\",\n      \"unique_id\": \"map0xdead001load_power\",\n      \"state_topic\": \"microart/map0xdead001load_power/state\",\n      \"name\": \"Load Power\"\n    },\n    \"net_power\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"power\",\n      \"unit_of_measurement\": \"W\",\n      \"unique_id\": \"map0xdead001net_power\",\n      \"state_topic\": \"microart/map0xdead001net_power/state\",\n      \"name\": \"Net Power\"\n    },\n    \"net_voltage\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"voltage\",\n      \"unit_of_measurement\": \"V\",\n      \"unique_id\": \"map0xdead001net_voltage\",\n      \"state_topic\": \"microart/map0xdead001net_voltage/state\",\n      \"name\": \"Net Voltage\"\n    },\n    \"output_voltage\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"voltage\",\n      \"unit_of_measurement\": \"V" \
    "\",\n      \"unique_id\": \"map0xdead001output_voltage\",\n      \"state_topic\": \"microart/map0xdead001output_voltage/state\",\n      \"name\": \"Output Voltage\"\n    },\n    \"battery_temperature\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"temperature\",\n      \"unit_of_measurement\": \"\\u00b0C\",\n      \"unique_id\": \"map0xdead001battery_temperature\",\n      \"state_topic\": \"microart/map0xdead001battery_temperature/state\",\n      \"name\": \"Battery Temperature\"\n    },\n    \"tor_temperature\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"temperature\",\n      \"unit_of_measurement\": \"\\u00b0C\",\n      \"unique_id\": \"map0xdead001tor_temperature\",\n      \"state_topic\": \"microart/map0xdead001tor_temperature/state\",\n      \"name\": \"Tor Temperature\"\n    },\n    \"transistor_temperature\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"temperature\",\n      \"unit_of_measurement" \
    "\": \"\\u00b0C\",\n      \"unique_id\": \"map0xdead001transistor_temperature\",\n      \"state_topic\": \"microart/map0xdead001transistor_temperature/state\",\n      \"name\": \"Transistor Temperature\"\n    },\n    \"net_energy\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"energy\",\n      \"unit_of_measurement\": \"kWh\",\n      \"unique_id\": \"map0xdead001net_energy\",\n      \"state_topic\": \"microart/map0xdead001net_energy/state\",\n      \"name\": \"Net Energy\"\n    },\n    \"battery_energy\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"energy\",\n      \"unit_of_measurement\": \"kWh\",\n      \"unique_id\": \"map0xdead001battery_energy\",\n      \"state_topic\": \"microart/map0xdead001battery_energy/state\",\n      \"name\": \"Battery Energy\"\n    },\n    \"charge_energy\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"energy\",\n      \"unit_of_measurement\": \"kWh\",\n      \"unique_id\": \"m" \
    "ap0xdead001charge_energy\",\n      \"state_topic\": \"microart/map0xdead001charge_energy/state\",\n      \"name\": \"Charge Energy\"\n    },\n    \"system_mode\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"enum\",\n      \"options\": [\"Off\", \"Off+Net\", \"On\", \"On+Net\", \"Charging+Net\", \"Uknown\"],\n      \"unique_id\": \"map0xdead001system_mode\",\n      \"state_topic\": \"microart/map0xdead001system_mode/state\",\n      \"name\": \"System Mode\"\n    },\n    \"charge_needed\": {\n      \"p\": \"binary_sensor\",\n      \"unique_id\": \"map0xdead001charge_needed\",\n      \"state_topic\": \"microart/map0xdead001charge_needed/state\",\n      \"name\": \"Charge Needed\"\n    },\n    \"charge_mode\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"enum\",\n      \"options\": [\"Ilow\", \"Umax\", \"End\", \"Bulk\", \"NotCh\"],\n      \"unique_id\": \"map0xdead001charge_mode\",\n      \"state_topic\": \"microart/ma" \
    "p0xdead001charge_mode/state\",\n      \"name\": \"Charge mode\"\n    },\n    \"battery_state\": {\n      \"p\": \"sensor\",\n      \"device_class\": \"enum\",\n      \"options\": [\"Low\", \"Min\", \"Med\", \"Norm\", \"Max\", \"Hi\"],\n      \"unique_id\": \"map0xdead001battery_state\",\n      \"state_topic\": \"microart/map0xdead001battery_state/state\",\n      \"name\": \"Battery voltage state\"\n    },\n    \"warnings\": {\n      \"p\": \"sensor\",\n      \"unique_id\": \"map0xdead001warnings\",\n      \"state_topic\": \"microart/map0xdead001warnings/state\",\n      \"name\": \"System Warnings\"\n    },\n    \"errors\": {\n      \"p\": \"sensor\",\n      \"unique_id\": \"map0xdead001errors\",\n      \"state_topic\": \"microart/map0xdead001errorss/state\",\n      \"name\": \"System Errors\"\n    }\n  },\n  \"state_topic\": \"microart/map0xdead001/state\"\n}\n";

const size_t map_json_len = sizeof(map_json) - 1; // Исключая завершающий нулевой символ

#endif // map_json_IMPLEMENTATION

#ifdef __cplusplus
}
#endif

#endif // MAP_JSON_H
