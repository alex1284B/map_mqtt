/*
 * This project reads data from a Microart MAP inverter via RS232 serial communication
 * and publishes it to an MQTT broker over Wi-Fi using an ESP32.
 * The MQTT broker then forwards the data to Home Assistant, which is assumed to be the final consumer.
 *
 * Data flow:
 * MAP Inverter → (RS232 Serial) → ESP32 → (MQTT over Wi-Fi) → MQTT Broker → Home Assistant
 *
 * Based on the ESP-IDF MQTT example.

 * MQTT (over TCP) Example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <inttypes.h>
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "protocol_examples_common.h"
#include "esp_timer.h"

#include "esp_log.h"
#include "mqtt_client.h"
#include "map_system.h"

static int uart_serial = CONFIG_MAP_UART_PORT_NUM;
#define TXD_PIN (CONFIG_MAP_UART_TXD)
#define RXD_PIN (CONFIG_MAP_UART_RXD)

// MAPID should be equalt to JSON part of the state_topic
// "state_topic": "microart/map0xdead001net_power/state",
// it should be unique for two different MAPs in a single HA
static const char *MAPID = "map0xdead001"; //model topic
static const char *MART = "microart"; //base topic
static const char *TAG = "mqtt_example";

extern void publish_device_discovery(esp_mqtt_client_handle_t client,
						const char* baseTopic,
						const char* modelTopic);
extern int publish_all_sensors(esp_mqtt_client_handle_t client,
						const char* baseTopic,
						const char* modelTopic,
						const MAP_System_t* map_sys);

static void log_error_if_nonzero(const char *message, int error_code)
{
	if (error_code != 0) {
		ESP_LOGE(TAG, "Last error %s: 0x%x", message, error_code);
	}
}

/*
 * @brief Event handler registered to receive MQTT events
 *
 *  This function is called by the MQTT client event loop.
 *
 * @param handler_args user data registered to the event.
 * @param base Event base for the handler(always MQTT Base in this example).
 * @param event_id The id for the received event.
 * @param event_data The data for the event, esp_mqtt_event_handle_t.
 */
enum network_states {
	CONNECTED,
	DISCONNECTED
};

enum network_states ns = DISCONNECTED;

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
	ESP_LOGD(TAG, "Event dispatched from event loop base=%s, event_id=%" PRIi32 "", base, event_id);
	esp_mqtt_event_handle_t event = event_data;
	esp_mqtt_client_handle_t client = event->client;
	int msg_id;
	switch ((esp_mqtt_event_id_t)event_id) {
	case MQTT_EVENT_CONNECTED:
		ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");

		ns = CONNECTED;
		publish_device_discovery(client, MART, MAPID);
		publish_all_sensors(client, MART, MAPID, (MAP_System_t *) map_ram);

		msg_id = esp_mqtt_client_subscribe(client, "homeassistant/status", 0);
		ESP_LOGI(TAG, "sent subscribe successful, msg_id=%d", msg_id);

		break;
	case MQTT_EVENT_DISCONNECTED:
		ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
		ns = DISCONNECTED;
		break;
	case MQTT_EVENT_SUBSCRIBED:
		ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
		//msg_id = esp_mqtt_client_publish(client, "/topic/qos0", "data", 0, 0, 0);
		//ESP_LOGI(TAG, "sent publish successful, msg_id=%d", msg_id);
		break;
	case MQTT_EVENT_UNSUBSCRIBED:
		ESP_LOGI(TAG, "MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
		break;
	case MQTT_EVENT_PUBLISHED:
		ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
		break;
	case MQTT_EVENT_DATA:
		ESP_LOGI(TAG, "MQTT_EVENT_DATA");
		printf("TOPIC=%.*s\r\n", event->topic_len, event->topic);
		printf("DATA=%.*s\r\n", event->data_len, event->data);

		if (!strncmp(event->data, "online", (6 < event->data_len ? 6 : event->data_len)))
			publish_device_discovery(client, MART, MAPID);

		break;
	case MQTT_EVENT_ERROR:
		ESP_LOGI(TAG, "MQTT_EVENT_ERROR");
		if (event->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
			log_error_if_nonzero("reported from esp-tls", event->error_handle->esp_tls_last_esp_err);
			log_error_if_nonzero("reported from tls stack", event->error_handle->esp_tls_stack_err);
			log_error_if_nonzero("captured as transport's socket errno",  event->error_handle->esp_transport_sock_errno);
			ESP_LOGI(TAG, "Last errno string (%s)", strerror(event->error_handle->esp_transport_sock_errno));
		}
		break;
	default:
		ESP_LOGI(TAG, "Other event id:%d", event->event_id);
		break;
	}
}

static esp_mqtt_client_handle_t mqtt_app_start(void)
{
	esp_mqtt_client_config_t mqtt_cfg = {
		.broker.address.uri = CONFIG_BROKER_URL,
	};
#if CONFIG_BROKER_URL_FROM_STDIN
	char line[128];

	if (strcmp(mqtt_cfg.broker.address.uri, "FROM_STDIN") == 0) {
		int count = 0;
		printf("Please enter url of mqtt broker\n");
		while (count < 128) {
			int c = fgetc(stdin);
			if (c == '\n') {
				line[count] = '\0';
				break;
			} else if (c > 0 && c < 127) {
				line[count] = c;
				++count;
			}
			vTaskDelay(10 / portTICK_PERIOD_MS);
		}
		mqtt_cfg.broker.address.uri = line;
		printf("Broker url: %s\n", line);
	} else {
		ESP_LOGE(TAG, "Configuration mismatch: wrong broker url");
		abort();
	}
#endif /* CONFIG_BROKER_URL_FROM_STDIN */

	esp_mqtt_client_handle_t client = esp_mqtt_client_init(&mqtt_cfg);
	/* The last argument may be used to pass data to the event handler, in this example mqtt_event_handler */
	esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
	esp_mqtt_client_start(client);
	return client;
}

static unsigned int sent_updates = 1;
static unsigned int timer_updates = 1;

/* Timer data for periodic updates */
static void timer_callback_update(void *arg)
{
	int rc;
	esp_mqtt_client_handle_t *client = (esp_mqtt_client_handle_t*) arg;
	ESP_LOGI(TAG, "Timer update");

	if (timer_updates == UINT_MAX) {
		timer_updates = 0;
		sent_updates = 0;
	}
	timer_updates++;
	//Evristic to detect some problems with a network or rs232, trying to reboot
	//timer every minute, 15minutes without updates
	if ((timer_updates - sent_updates) > 15)
		esp_restart();
	//When network is lost don't update
	if (ns == DISCONNECTED)
		return;

	//Reread data from map and publish
	ram_valid = false;
	rc = map_ram_read(uart_serial);
	// publish discovery every 64 update ( ~ 1hour )
	if (!rc && (sent_updates & 0x3F) == 0)
		publish_device_discovery(*client, MART, MAPID);
	if (!rc)
		rc = publish_all_sensors(*client, "microart", "map0xdead001", (MAP_System_t *) map_ram);
	if (rc >= 0)
		sent_updates++;
}
esp_timer_create_args_t map_timer_args = {
	.callback = &timer_callback_update,
};
esp_mqtt_client_handle_t cl;
esp_timer_handle_t map_timer_handle;

static esp_err_t initialise_serial(int uart_num) {
	const uart_config_t uart_config = {
		.baud_rate = CONFIG_MAP_UART_BAUD_RATE,
		.data_bits = UART_DATA_8_BITS,
		.parity = UART_PARITY_DISABLE,
		.stop_bits = UART_STOP_BITS_1,
		.flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
		.source_clk = UART_SCLK_DEFAULT,
	};
	// We won't use a buffer for sending data.
	ESP_ERROR_CHECK(uart_driver_install(uart_num, CONFIG_MAP_TASK_STACK_SIZE, 0, 0, NULL, 0));
	ESP_ERROR_CHECK(uart_param_config(uart_num, &uart_config));
	ESP_ERROR_CHECK(uart_set_pin(uart_num, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE,
								 UART_PIN_NO_CHANGE));
	return ESP_OK;
}

void app_main(void)
{
	ESP_LOGI(TAG, "[APP] Startup..");
	ESP_LOGI(TAG, "[APP] Free memory: %" PRIu32 " bytes", esp_get_free_heap_size());
	ESP_LOGI(TAG, "[APP] IDF version: %s", esp_get_idf_version());

	esp_log_level_set("*", ESP_LOG_INFO);
	esp_log_level_set("mqtt_client", ESP_LOG_VERBOSE);
	esp_log_level_set("mqtt_example", ESP_LOG_VERBOSE);
	esp_log_level_set("transport_base", ESP_LOG_VERBOSE);
	esp_log_level_set("esp-tls", ESP_LOG_VERBOSE);
	esp_log_level_set("transport", ESP_LOG_VERBOSE);
	esp_log_level_set("outbox", ESP_LOG_VERBOSE);

	ESP_ERROR_CHECK(nvs_flash_init());
	ESP_ERROR_CHECK(initialise_serial(uart_serial));
	ESP_ERROR_CHECK(esp_netif_init());
	ESP_ERROR_CHECK(esp_event_loop_create_default());

	/* This helper function configures Wi-Fi or Ethernet, as selected in menuconfig.
	 * Read "Establishing Wi-Fi or Ethernet Connection" section in
	 * examples/protocols/README.md for more information about this function.
	 */
	ESP_ERROR_CHECK(example_connect());
	while(map_ram_read(uart_serial) < 0) {
		ESP_LOGI(TAG, "Failed to get data from MAP, trying to repeat in 1minute");
		sleep(60);
	};
	cl = mqtt_app_start();
	if (cl) {
		map_timer_args.arg = (void*)&cl;
		ESP_ERROR_CHECK(esp_timer_create(&map_timer_args, &map_timer_handle));
		// start a periodic timer to fire every 60 second (1s = 1,000,000 microseconds)
		ESP_ERROR_CHECK(esp_timer_start_periodic(map_timer_handle, 60000000));
	}
}
