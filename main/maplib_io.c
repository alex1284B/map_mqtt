#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <unistd.h>
#include "driver/uart.h"
#include "map_system.h"

#define MAP_IO_BULK 256
#include "esp_log.h"
#define TAG "map_serial"
/**
 io protocol

send: [r/w cmd][payload size (max 256 /0-255/)][addr_high][addr_low][data][checksum]
recv: [ e | o ] [ payload ] [ checksum ]
*/

//The MAP inverter communicates slowly, so data is read using multiple read attempts.
static int wrappper_read_bytes(int fd, void *buf, size_t buf_size) {
	int rc = -EIO, try = 10;

	while (try--) {
		rc = uart_read_bytes(fd, buf, buf_size, 200);
		if (rc < 0) {
			ESP_LOGI(TAG, "uart_read_bytes failed %s\n",
			 esp_err_to_name(rc));
			return -EIO;
		}
		if (rc > 0)
			break;

		usleep(10000);
		ESP_LOGI(TAG, "Try %d", try);
	}
	return rc;
}

static int map_send_echo(int fd, uint8_t d)
{
	uint8_t data = d;
	uint8_t echo;
	int rc;

	rc = uart_write_bytes(fd, &data, sizeof(data));
	if (rc != sizeof(data)) {
		ESP_LOGI(TAG, "uart_write_bytes failed %s\n", esp_err_to_name(rc));
		return -EIO;
	}
	ESP_ERROR_CHECK(uart_wait_tx_done(fd, 100));

	rc = wrappper_read_bytes(fd, &echo, sizeof(data));

	if (rc != sizeof(data) || echo != data) {
		ESP_LOGI(TAG, "echo byte is wrong");
		return -EIO;
	}
	ESP_LOGI(TAG, "byte %02x sent %c", (char) d, (char) d);
	return 0;
}

static int map_recv_echo(int fd, uint8_t *data)
{
	int rc;

	rc = wrappper_read_bytes(fd, data, sizeof(*data));
	if (rc != sizeof(*data)) {
		ESP_LOGI(TAG, "read data size %d, rc %d", sizeof(*data), rc);
		return -EIO;
	}
	rc = uart_write_bytes(fd, data, sizeof(*data));
	if (rc != sizeof(*data)) {
			ESP_LOGI(TAG, "writte data size %d, rc %d", sizeof(*data), rc);
		return -EIO;
	}

	ESP_ERROR_CHECK(uart_wait_tx_done(fd, 100));

//	ESP_LOGI(TAG, "byte %02x is received %c", (char) *data, (char) *data);
	return 0;
}

static int map_send_char(int fd, uint8_t data, uint8_t *sum)
{
	int rc;

	if (data == '\n') {
		*sum += 0xDB + 0xDC;

		rc = map_send_echo(fd, 0xDB);
		if (rc)
			return rc;

		return map_send_echo(fd, 0xDC);
	}

	if (data == 0xDB) {
		*sum += 0xDB + 0xDD;

		rc = map_send_echo(fd, 0xDB);
		if (rc)
			return rc;

		return map_send_echo(fd, 0xDD);
	}

	*sum += data;
	return map_send_echo(fd, data);
}

// checksum from data + checksum itself == 0
// if checksum != \n - extra \n needs
static int map_send_csum(int fd, uint8_t sum)
{
	uint16_t s = 0x100 - sum;
	int rc;

	rc = map_send_echo(fd, (char) (s & 0xFF));
	if (rc)
		return rc;

	if (s !=  '\n')
		rc = map_send_echo(fd, '\n');
	return rc;
}

int map_send_cmd(int fd, enum MAP_SIN_CMD cmd, uint16_t addr, uint16_t size, void *ptr)
{
	int rc;
	uint8_t sum = 0;

	rc = map_send_char(fd, cmd, &sum);
	if (rc)
		return rc;
//	return map_send_csum(fd, sum);

	/* -1 to convert into index */
	size -= 1;
	rc = map_send_char(fd, size, &sum);
	if (rc)
		return rc;

	rc = map_send_char(fd, addr >> 8, &sum);
	if (rc)
		return rc;

	rc = map_send_char(fd, addr & 0xFF, &sum);
	if (rc)
		return rc;

	if (ptr) {
		/* XXX loop */
	}
	return map_send_csum(fd, sum);
}

static int map_recv_char(int fd, uint8_t *data, uint8_t *csum)
{
	int rc;
	uint8_t code;

	rc = map_recv_echo(fd, &code);
	if (rc)
		return rc;

	*csum += code;

	/* Special handling required: the second byte requires additional analysis. */
	if (code == 0xDB) {
		uint8_t	_code;

		rc = map_recv_echo(fd, &_code);
		if (rc)
			return rc;

		*csum += _code;

		switch(_code) {
		case 0xDC:
			*data = 0x0A;
			break;
		case 0xDD:
			*data = 0xDB;
			break;
		default:
			ESP_LOGI(TAG, "invalid second code %#0x\n", _code);
			return -EPROTO;
		}
	} else {
		*data = code;
	}

	return 0;
}

int map_read_answer(int fd, uint8_t *data, uint16_t size)
{
	uint8_t cmd;
	uint8_t sum = 0;
	uint8_t _sum; // csum from MAP
	uint8_t ecode;
	unsigned int i = 0;
	int rc;

	rc = map_recv_char(fd, &cmd, &sum);
	if (rc)
		return rc;

	if (cmd == ERROR_CMD) {
		rc = map_recv_char(fd, &ecode, &sum);
		if (rc)
			return rc;
		goto csum;
	}
	if (cmd != OUT_CMD)
		return -EPROTO;

	// bulk data
	for(i = 0; i < size; i++) {
		rc = map_recv_char(fd, data, &sum);
		if (rc)
			return rc;

		data++;
	}

csum:
	if (cmd == ERROR_CMD)
		ESP_LOGI(TAG, "Got error %d", ecode);

	rc = map_recv_char(fd, &_sum, &sum);
	if (rc)
		return rc;


	if (_sum != '\n') {
		uint8_t echo;
		uint8_t	e1;

		rc = map_recv_char(fd, &echo, &e1);
		if (rc)
			return rc;
	}

	if (sum != 0)
		return -EPROTO;

	return cmd == ERROR_CMD ? -(512+ecode) : i;
}

static int map_io_read(int fd, uint8_t *data, uint16_t addr, uint16_t size)
{
	int rc;
	uint16_t pos;
	uint16_t sz;

	for(pos = 0; pos < size; pos += MAP_IO_BULK) {
		sz = size - pos;
		sz = sz > MAP_IO_BULK ? MAP_IO_BULK : sz;

		rc = map_send_cmd(fd, READ_CMD, addr + pos, sz, NULL);
		if (rc < 0) {
			ESP_LOGI(TAG, "send cmd failed, rc %d", rc);
			return rc;
		}

		rc = map_read_answer(fd, data + pos, sz);
		if (rc < 0)
			return rc;
		ESP_LOGI(TAG, "Got answer len %d", rc);
	}
	return 0;
}

uint8_t *epprom;
bool epprom_valid = false; // set this to false to refresh ROM

int map_epprom_read(int fd)
{
	int rc = 0;

	if (epprom_valid)
		return 0;

	if (epprom == NULL) {
		epprom = malloc(EPROM_SIZE);
	}
	if (epprom == NULL)
		return -ENOMEM;

	rc = map_io_read(fd, epprom, EPROM_START, EPROM_SIZE);
	if (rc < 0)
		return rc;

	epprom_valid = true;

	return 0;
}

uint8_t *map_ram;
bool ram_valid = false; // set this to false to refresh ROM

int map_ram_read(int fd)
{
	int rc = 0;
	int loop = 5;

	if (ram_valid)
		return 0;

	if (map_ram == NULL) {
		map_ram = malloc(RAM_SIZE);
	}
	if (map_ram == NULL)
		return -ENOMEM;

	do {
		rc = map_io_read(fd, map_ram, 0x400, 1);
		ESP_LOGI(TAG, "Read map state %s %08x", rc ? "failed" : "success", rc ? rc : map_ram[0]);
		loop--;
		usleep(3000000);
	} while (rc < 0 && loop > 0);

	rc = map_io_read(fd, map_ram, RAM_START, RAM_SIZE);
	if (rc < 0)
		return rc;

	ram_valid = true;

	return 0;
}

/**
 * Функция вывода основной информации о состоянии системы МАП
 *
 * @param map_sys Указатель на структуру системы МАП
 * @param buffer Указатель на буфер для вывода текста
 * @param size Размер буфера
 * @return Количество записанных символов (как snprintf)
 */
int print_map_system_info(const MAP_System_t* map_sys, char* buffer, size_t size) {
	// Проверка входных параметров
	if (!map_sys || !buffer || size == 0) {
		return 0;
	}

	// Определение режима работы
	char mode_str[30] = "Неизвестно";
	if (IS_MODE_OFF(map_sys)) {
		snprintf(mode_str, sizeof(mode_str), "Выключен");
	} else if (IS_MODE_OFFNET(map_sys)) {
		snprintf(mode_str, sizeof(mode_str), "Выкл+сеть");
	} else if (IS_MODE_ON(map_sys)) {
		snprintf(mode_str, sizeof(mode_str), "Генерация");
	} else if (IS_MODE_ONNET(map_sys)) {
		snprintf(mode_str, sizeof(mode_str), "Сеть+ген");
	} else if (IS_MODE_ONCHARGE(map_sys)) {
		snprintf(mode_str, sizeof(mode_str), "Заряд+сеть");
	}

	// Определение состояния заряда АКБ (с учетом приоритета)
	char charge_str[40] = "Нет заряда";
	if (IS_CHARGE_ILOW(map_sys) && IS_CHARGE_NEED(map_sys)) {
		snprintf(charge_str, sizeof(charge_str), "Буферный заряд");
	} else if (IS_CHARGE_UMAX(map_sys) && IS_CHARGE_NEED(map_sys)) {
		snprintf(charge_str, sizeof(charge_str), "Дозаряд");
	} else if (IS_CHARGE_END(map_sys) && IS_CHARGE_NEED(map_sys)) {
		snprintf(charge_str, sizeof(charge_str), "2-я ступень заряда");
	} else if (IS_CHARGE_NEED(map_sys)) {
		snprintf(charge_str, sizeof(charge_str), "Заряд необходим");
	}

	// Определение состояния напряжения АКБ
	char uacc_state[42] = "Неизвестно";
	if (IS_STATE_UACC_LOW(map_sys)) {
		snprintf(uacc_state, sizeof(uacc_state), "Критически низкое");
	} else if (IS_STATE_UACC_MIN(map_sys)) {
		snprintf(uacc_state, sizeof(uacc_state), "Ниже минимума");
	} else if (IS_STATE_UACC_MED(map_sys)) {
		snprintf(uacc_state, sizeof(uacc_state), "Ниже нормы");
	} else if (IS_STATE_UACC_NORM(map_sys)) {
		snprintf(uacc_state, sizeof(uacc_state), "В норме");
	} else if (IS_STATE_UACC_MAX(map_sys)) {
		snprintf(uacc_state, sizeof(uacc_state), "Выше окончания заряда");
	} else if (IS_STATE_UACC_HI(map_sys)) {
		snprintf(uacc_state, sizeof(uacc_state), "Выше максимума");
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

	// Проверка датчиков температуры
	char temp_status[50] = "";
	if (map_sys->temp_off.t_okr) {
		strncat(temp_status, "АКБ:датчик отсутствует ", sizeof(temp_status) - strlen(temp_status) - 1);
	}
	if (map_sys->temp_off.t_tor) {
		strncat(temp_status, "Тор:датчик отсутствует ", sizeof(temp_status) - strlen(temp_status) - 1);
	}
	if (map_sys->temp_off.t_rad) {
		strncat(temp_status, "Транз:датчик отсутствует ", sizeof(temp_status) - strlen(temp_status) - 1);
	}
	if (strlen(temp_status) == 0) {
		snprintf(temp_status, sizeof(temp_status), "Все датчики подключены");
	}

	// Вычисление статистики
	uint32_t net_kwh = (map_sys->m_powhour_net_hh << 16) | (map_sys->m_powhour_net_h << 8) | map_sys->m_powhour_net_l;
	uint32_t map_kwh = (map_sys->m_powhour_map_hh << 16) | (map_sys->m_powhour_map_h << 8) | map_sys->m_powhour_map_l;
	uint32_t charge_kwh = (map_sys->m_powhour_map_charge_hh << 16) | (map_sys->m_powhour_map_charge_h << 8) | map_sys->m_powhour_map_charge_l;

	// Проверка наличия ошибок
	char errors[50] = "Нет";
	if (HAS_ERRJM_ACC_LOW(map_sys) ||
		HAS_ERRJ_ACC_DISCH(map_sys) ||
		HAS_ERRJ_POW_ACC_MAX(map_sys) ||
		HAS_ERRJ_TEMPER(map_sys) ||
		HAS_ERRJ_CULLER(map_sys)) {
		snprintf(errors, sizeof(errors), "Есть ошибки!");
	}

	// Проверка наличия предупреждений
	char warnings[50] = "Нет";
	if (HAS_WARNING_NET_LIMIT(map_sys) ||
		HAS_WARNING_PULS_OUT(map_sys) ||
		HAS_WARNING_PULS_NET(map_sys)) {
		snprintf(warnings, sizeof(warnings), "Есть предупреждения");
	}

	// Проверка состояния BMS
	char bms_status[50] = "Нет";
	if (IS_BMS_DISCH_GEN_OFF(map_sys) || IS_BMS_OVERCH_CH_OFF(map_sys)) {
		snprintf(bms_status, sizeof(bms_status), "BMS: ");
		if (IS_BMS_DISCH_GEN_OFF(map_sys)) strncat(bms_status, "разряд ", sizeof(bms_status) - strlen(bms_status) - 1);
		if (IS_BMS_OVERCH_CH_OFF(map_sys)) strncat(bms_status, "перезаряд ", sizeof(bms_status) - strlen(bms_status) - 1);
	}

	// Проверка состояния входов сети (только для DOMINATOR)
	char net_input_status[50] = "Сеть недоступна";
	if (IS_FUNET1_NORM(map_sys) || IS_FUNET2_NORM(map_sys)) {
		snprintf(net_input_status, sizeof(net_input_status), "Сеть: ");
		if (IS_FUNET1_NORM(map_sys)) strncat(net_input_status, "вход1 ", sizeof(net_input_status) - strlen(net_input_status) - 1);
		if (IS_FUNET2_NORM(map_sys)) strncat(net_input_status, "вход2 ", sizeof(net_input_status) - strlen(net_input_status) - 1);
		if (IS_ACTIV_NET2(map_sys)) strncat(net_input_status, "(активный вход2)", sizeof(net_input_status) - strlen(net_input_status) - 1);
	}

	// Проверка ЭКО режима
	char eco_status[50] = "Не активен";
	if (IS_ECO_GEN_OFF(map_sys) || IS_TARIF_MIN(map_sys)) {
		snprintf(eco_status, sizeof(eco_status), "ЭКО: ");
		if (IS_ECO_GEN_OFF(map_sys)) strncat(eco_status, "выход из генерации ", sizeof(eco_status) - strlen(eco_status) - 1);
		if (IS_TARIF_MIN(map_sys)) strncat(eco_status, "мин. тариф ", sizeof(eco_status) - strlen(eco_status) - 1);
	}

	// Проверка Pmax
	char pmax_status[50] = "Норма";
	if (IS_PMAX_ON_FULL(map_sys) || IS_PMAX_ON_UPLOAD(map_sys)) {
		snprintf(pmax_status, sizeof(pmax_status), "Pmax: ");
		if (IS_PMAX_ON_FULL(map_sys)) strncat(pmax_status, "перегрузка ", sizeof(pmax_status) - strlen(pmax_status) - 1);
		if (IS_PMAX_ON_UPLOAD(map_sys)) strncat(pmax_status, "подкачка ", sizeof(pmax_status) - strlen(pmax_status) - 1);
	}

	// Формирование вывода
	int written = snprintf(buffer, size,
		"=== Состояние системы МАП ===\n"
		"Режим: %s\n"
		"Заряд: %s\n"
		"Напряжение АКБ: %.1fВ (%s)\n"
		"Ток АКБ: %.1fА\n"
		"Мощность: %dВт (нагрузка), %dВт (сеть)\n"
		"Сеть: %dВ, Выход: %dВ\n"
		"Входы: %s\n"
		"Температуры: АКБ=%d°C, Тор=%d°C, Транз=%d°C\n"
		"Статус датчиков: %s\n"
		"Статистика:\n"
		"  Сеть: %.1fкВт·ч\n"
		"  АКБ: %.1fкВт·ч\n"
		"  Заряд: %.1fкВт·ч\n"
		"BMS: %s\n"
		"ЭКО режим: %s\n"
		"Pmax: %s\n"
		"Ошибки: %s\n"
		"Предупреждения: %s",
		mode_str,
		charge_str,
		uacc, uacc_state,
		iacc,
		pload, pnet,
		unet, uout,
		net_input_status,
		temp_acc, temp_tor, temp_tr,
		temp_status,
		net_kwh / 100.0f,
		map_kwh / 100.0f,
		charge_kwh / 100.0f,
		bms_status,
		eco_status,
		pmax_status,
		errors,
		warnings
	);

	// Проверка, не превышен ли размер буфера
	if (written < 0) return 0;
	if ((size_t)written >= size) return (int)size - 1;

	return written;
}

/**
 * @brief Записывает строку с описанием активных предупреждений (rs_warning) в буфер.
 *
 * Эта функция проверяет битовые флаги в поле `rs_warning` структуры MAP_System_t
 * с использованием макросов HAS_WARNING_..., и формирует человекочитаемую строку
 * на английском языке, перечисляющую активные предупреждения, разделяя их точкой с запятой.
 *
 * @param map_sys Указатель на структуру MAP_System_t.
 * @param buffer Буфер, в который будет записана строка предупреждений.
 * @param buffer_size Размер буфера `buffer` в байтах.
 * @return Количество символов, которое *было бы* записано в буфер, если бы его
 *         размер был неограничен (не считая завершающего нулевого байта).
 *         Если возвращаемое значение >= buffer_size, строка была усечена.
 *         Возвращает отрицательное значение в случае ошибки (например, NULL map_sys или buffer).
 */
int format_map_system_warnings(const MAP_System_t *map_sys, char *buffer, size_t buffer_size) {
	// Проверка входных аргументов
	if (map_sys == NULL || buffer == NULL || buffer_size == 0) {
		if (buffer && buffer_size > 0) {
			buffer[0] = '\0';
		}
		return -1;
	}

	// Инициализация буфера пустой строкой
	buffer[0] = '\0';
	int total_written = 0; // Общее количество записанных символов
	int written;           // Количество символов, записанных на текущей итерации
	bool is_first = true;  // Флаг для добавления разделителя

	// Макрос для упрощения добавления предупреждений
	// Проверяет флаг, и если он установлен, добавляет описание в буфер
	#define ADD_WARNING(check_macro, description)                           \
		do {                                                                \
			if (check_macro(map_sys)) {                                     \
			    if (!is_first) {                                            \
			        written = snprintf(buffer + total_written,              \
			                           buffer_size - total_written, "; ");  \
			        if (written < 0) goto error;                            \
			        total_written += written;                               \
			    }                                                           \
			    written = snprintf(buffer + total_written,                  \
			                       buffer_size - total_written,             \
			                       "%s", (description));                    \
			    if (written < 0) goto error;                                \
			    total_written += written;                                   \
			    is_first = false;                                           \
			}                                                               \
		} while(0)

	// Проверяем каждый флаг с помощью соответствующего макроса и добавляем описание
	ADD_WARNING(HAS_WARNING_TRANSFER_BUT, "No action for button combination");
	ADD_WARNING(HAS_WARNING_NET_LIMIT, "Grid voltage out of limits");
	ADD_WARNING(HAS_WARNING_PULS_OUT, "Stray voltage on output or load spikes");
	ADD_WARNING(HAS_WARNING_PULS_NET, "Grid voltage spikes");
	ADD_WARNING(HAS_WARNING_BUT_ERR, "Button stuck");
	ADD_WARNING(HAS_WARNING_NO_TRANSFER_CHARGE, "Transfer to charge not possible - no grid");
	ADD_WARNING(HAS_WARNING_POW_MAP_OVER_DIZEL, "Load power exceeds grid limit");
	ADD_WARNING(HAS_WARNING_NO_STAB_NET, "Grid unstable");

	#undef MAP_ADD_WARNING // Удаляем временный макрос

	// Если ни одно предупреждение не было добавлено
	if (is_first) {
		written = snprintf(buffer, buffer_size, "No warnings");
		if (written < 0) goto error;
		total_written = written;
	}
	// Гарантируем завершение строки (snprintf обычно делает это)
	// но на случай переполнения буфера принудительно завершаем
	else if (total_written < (int)buffer_size) {
		// Строка уже завершена snprintf, но на всякий случай
		// buffer[total_written] = '\0'; // Не нужно, snprintf уже сделал
	} else if (buffer_size > 0) {
		// Буфер переполнен, snprintf завершил строку на buffer_size - 1
		buffer[buffer_size - 1] = '\0';
	}

	return total_written;

// Метка для обработки ошибок snprintf
error:
	if (buffer && buffer_size > 0) {
		buffer[0] = '\0';
	}
	return -1;
}

/**
 * @brief Записывает строку с описанием активных ошибок (rs_err_job_m и rs_err_job) в буфер.
 *
 * Эта функция проверяет битовые флаги в полях `rs_err_job_m` и `rs_err_job`
 * структуры MAP_System_t с использованием макросов HAS_ERRJ...,
 * и формирует человекочитаемую строку на английском языке, перечисляющую активные ошибки,
 * разделяя их точкой с запятой.
 *
 * @param map_sys Указатель на структуру MAP_System_t.
 * @param buffer Буфер, в который будет записана строка ошибок.
 * @param buffer_size Размер буфера `buffer` в байтах.
 * @return Количество символов, которое *было бы* записано в буфер, если бы его
 *         размер был неограничен (не считая завершающего нулевого байта).
 *         Если возвращаемое значение >= buffer_size, строка была усечена.
 *         Возвращает отрицательное значение в случае ошибки.
 */
int format_map_system_errors(const MAP_System_t *map_sys, char *buffer, size_t buffer_size) {
	// Проверка входных аргументов
	if (map_sys == NULL || buffer == NULL || buffer_size == 0) {
		if (buffer && buffer_size > 0) {
			buffer[0] = '\0';
		}
		return -1;
	}

	// Инициализация буфера пустой строкой
	buffer[0] = '\0';
	int total_written = 0; // Общее количество записанных символов
	int written;           // Количество символов, записанных на текущей итерации
	bool is_first = true;  // Флаг для добавления разделителя

	// Макрос для упрощения добавления ошибок
	// Проверяет флаг через макрос, и если он установлен, добавляет описание в буфер
	#define ADD_ERROR(check_macro, description)                             \
		do {                                                                \
			if (check_macro(map_sys)) {                                     \
			    if (!is_first) {                                            \
			        written = snprintf(buffer + total_written,              \
			                           buffer_size - total_written, "; ");  \
			        if (written < 0) goto error;                            \
			        total_written += written;                               \
			    }                                                           \
			    written = snprintf(buffer + total_written,                  \
			                       buffer_size - total_written,             \
			                       "%s", (description));                    \
			    if (written < 0) goto error;                                \
			    total_written += written;                                   \
			    is_first = false;                                           \
			}                                                               \
		} while(0)

	// Проверяем каждый флаг ERRJM (Momentary/Transient Errors) с помощью макросов
	ADD_ERROR(HAS_ERRJM_ACC_LOW, "Battery fully discharged");
	ADD_ERROR(HAS_ERRJM_UACC_HI, "Battery voltage exceeded");
	ADD_ERROR(HAS_ERRJM_IACC_HI_CH, "Battery short circuit during charge");
	ADD_ERROR(HAS_ERRJM_IACC_HI, "Battery short circuit");
	ADD_ERROR(HAS_ERRJM_NET_RELE, "Main relay may be stuck");
	ADD_ERROR(HAS_ERRJM_PNET_KZ, "Grid short circuit");
	ADD_ERROR(HAS_ERRJM_CH_RELE_UOUT_ERR, "Stray voltage on output");
	ADD_ERROR(HAS_ERRJM_RESET, "Program reset occurred");

	// Проверяем каждый флаг ERRJ (Latching Errors) с помощью макросов
	ADD_ERROR(HAS_ERRJ_ACC_DISCH, "Battery discharged, shutdown imminent");
	ADD_ERROR(HAS_ERRJ_POW_ACC_MAX, "Battery overload");
	ADD_ERROR(HAS_ERRJ_POW_ACC_NOMINAL, "Load above nominal power");
	ADD_ERROR(HAS_ERRJ_TEMPER, "Temperature exceeded");
	ADD_ERROR(HAS_ERRJ_CULLER, "Fan not running");
	// Предполагая, что макрос для этого флага существует
	// ADD_ERROR(HAS_ERRJ_DIZ_NOT_START, "Generator failed to start");
	ADD_ERROR(HAS_ERRJ_MODE, "Operational mode failure");
	ADD_ERROR(HAS_ERRJ_KZ_CH, "Repeated charge short circuits");

	#undef ADD_ERROR // Удаляем временный макрос

	// Если ни одна ошибка не была добавлена
	if (is_first) {
		written = snprintf(buffer, buffer_size, "No errors");
		if (written < 0) goto error;
		total_written = written;
	}
	// Гарантируем завершение строки
	else if (total_written < (int)buffer_size) {
		// Строка уже завершена snprintf
	} else if (buffer_size > 0) {
		// Буфер переполнен
		buffer[buffer_size - 1] = '\0';
	}

	return total_written;

// Метка для обработки ошибок snprintf
error:
	if (buffer && buffer_size > 0) {
		buffer[0] = '\0';
	}
	return -1;
}

