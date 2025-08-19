#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include "esp_log.h"
#include "mqtt_client.h"
#include "map_system.h"
#include "map_json.h"

#define TAG "MQTT_HA"

// Value types for state publishing
typedef enum {
	VALUE_TYPE_BOOL,
	VALUE_TYPE_INT,
	VALUE_TYPE_FLOAT,
	VALUE_TYPE_STRING
} value_type_t;

// Publish a state value to MQTT
int  mqtt_state_value_pub(esp_mqtt_client_handle_t client, const char* base, const char* model,
						 const char* name, const void* value, value_type_t value_type) {
	char state_topic[400];

	// Construct the state topic directly (assuming base, model, name are pre-formatted)
	snprintf(state_topic, sizeof(state_topic), "%s/%s%s/state", base, model, name);

	// Convert value to string based on type
	char value_str[256] = {0};
	switch (value_type) {
		case VALUE_TYPE_BOOL:
			snprintf(value_str, sizeof(value_str), *(bool*)value ? "ON" : "OFF");
			break;
		case VALUE_TYPE_INT:
			snprintf(value_str, sizeof(value_str), "%d", *(int*)value);
			break;
		case VALUE_TYPE_FLOAT:
			snprintf(value_str, sizeof(value_str), "%.2f", *(float*)value);
			break;
		case VALUE_TYPE_STRING:
			strncpy(value_str, (const char*)value, sizeof(value_str) - 1);
			value_str[sizeof(value_str) - 1] = '\0'; // Ensure null termination
			break;
		default:
			ESP_LOGE(TAG, "Unsupported value type");
			return -EINVAL;
	}

	ESP_LOGI(TAG, "Sending '%s' to %s", value_str, state_topic);

	// Publish the value
	int msg_id = esp_mqtt_client_publish(client, state_topic, value_str, 0, 0, 0);
	ESP_LOGI(TAG, "Result: %d", msg_id);
	return msg_id;
}

void publish_device_discovery(esp_mqtt_client_handle_t client,
							const char* baseTopic,
							const char* modelTopic){

	// Сформируем топик для discovery
	char discovery_topic[256];
	snprintf(discovery_topic, sizeof(discovery_topic), "homeassistant/device/%s/config", modelTopic);

	// Сформируем JSON для всего устройства
	// В реальном коде этот JSON должен быть сформирован динамически
	// Для примера используем статический JSON

	ESP_LOGI(TAG, "Sending device discovery to %s", discovery_topic);
	ESP_LOGI(TAG, "Discovery payload: %s", map_json);

	// Публикуем сообщение с retain = true
	int msg_id = esp_mqtt_client_publish(client, discovery_topic, map_json, 0, 0, 1);
	ESP_LOGI(TAG, "Discovery result: %d", msg_id);
}

// Function to publish all sensor values from MAP_System_t structure
int publish_all_sensors(esp_mqtt_client_handle_t client,
						const char* baseTopic,
						const char* modelTopic,
						const MAP_System_t* map_sys) {
	int rc = -EINVAL;

	if (!map_sys) {
		ESP_LOGE(TAG, "MAP_System_t pointer is NULL");
		return rc;
	}

	// Вычисление напряжения и тока АКБ
	float uacc = GET_UACC_VOLTAGE(map_sys);
	float iacc = GET_IACC_AMP(map_sys);
	int pload = GET_PLOAD_WATT(map_sys);
	int pnet = GET_PNET_WATT(map_sys);

	// Вычисление напряжения сети
	int unet = GET_NET_VOLTAGE(map_sys);
	int uout = GET_OUT_VOLTAGE(map_sys);

	// Вычисление температур
	int temp_acc = (int8_t)map_sys->temp_grad0 - 50;  // Температура АКБ
	int temp_tor = (int8_t)map_sys->temp_grad1 - 50;  // Температура тора
	int temp_tr = (int8_t)map_sys->temp_grad2 - 50;   // Температура транзисторов

	// Вычисление статистики
	uint32_t net_kwh = (map_sys->m_powhour_net_hh << 16) | (map_sys->m_powhour_net_h << 8) | map_sys->m_powhour_net_l;
	uint32_t map_kwh = (map_sys->m_powhour_map_hh << 16) | (map_sys->m_powhour_map_h << 8) | map_sys->m_powhour_map_l;
	uint32_t charge_kwh = (map_sys->m_powhour_map_charge_hh << 16) | (map_sys->m_powhour_map_charge_h << 8) | map_sys->m_powhour_map_charge_l;

	float net_kwh_f = net_kwh / 100.0f;
	float map_kwh_f = map_kwh / 100.0f;
	float charge_kwh_f = charge_kwh / 100.0f;

	// Battery Voltage
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "battery_voltage", &uacc, VALUE_TYPE_FLOAT);
	if (rc < 0)
		return rc;

	// Battery Current
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "battery_current", &iacc, VALUE_TYPE_FLOAT);
	if (rc < 0)
		return rc;

	// Load Power
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "load_power", &pload, VALUE_TYPE_INT);
	if (rc < 0)
		return rc;

	// Net Power
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "net_power", &pnet, VALUE_TYPE_INT);
	if (rc < 0)
		return rc;

	// Net Voltage
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "net_voltage", &unet, VALUE_TYPE_INT);
	if (rc < 0)
		return rc;

	// Output Voltage
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "output_voltage", &uout, VALUE_TYPE_INT);
	if (rc < 0)
		return rc;

	// Battery Temperature
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "battery_temperature", &temp_acc, VALUE_TYPE_INT);
	if (rc < 0)
		return rc;

	// Tor Temperature
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "tor_temperature", &temp_tor, VALUE_TYPE_INT);
	if (rc < 0)
		return rc;

	// Transistor Temperature
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "transistor_temperature", &temp_tr, VALUE_TYPE_INT);
	if (rc < 0)
		return rc;

	// Net Energy
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "net_energy", &net_kwh_f, VALUE_TYPE_FLOAT);
	if (rc < 0)
		return rc;

	// Battery Energy
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "battery_energy", &map_kwh_f, VALUE_TYPE_FLOAT);
	if (rc < 0)
		return rc;

	// Charge Energy
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "charge_energy", &charge_kwh_f, VALUE_TYPE_FLOAT);
	if (rc < 0)
		return rc;

	// System Mode
	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "system_mode", get_system_mode(map_sys),
						 VALUE_TYPE_STRING);
	if (rc < 0)
		return rc;

	// Charge Status
	bool charge_need = IS_CHARGE_NEED(map_sys);

	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "charge_needed", &charge_need, VALUE_TYPE_BOOL);
	if (rc < 0)
		return rc;

	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "charge_mode", get_charge_mode(map_sys),
						 VALUE_TYPE_STRING);
	if (rc < 0)
		return rc;

	rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "battery_state", get_battery_state(map_sys),
						 VALUE_TYPE_STRING);
	if (rc < 0)
		return rc;

	char *ptr = malloc(1024);
	if (ptr) {
		rc = format_map_system_warnings(map_sys, ptr, 1024);

		if (rc > 0)
			rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "warnings", ptr, VALUE_TYPE_STRING);

		rc = format_map_system_errors(map_sys, ptr, 1024);

		if (rc > 0)
		   rc = mqtt_state_value_pub(client, baseTopic, modelTopic, "errorss", ptr, VALUE_TYPE_STRING);
		free(ptr);
	}
	return rc;
}

