#ifndef MAP_SYSTEM_H
#define MAP_SYSTEM_H

#include <stdint.h>

// Режимы работы МАП (все значения должны быть uint8_t, так как занимают 1 байт)
#define M_OFF        0  // МАП выключен (нет генерации) и нет сети на входе
#define M_OFFNET     1  // МАП выключен (нет генерации) но есть сеть на входе
#define M_ON         2  // МАП включен - происходит генерация 220В от АКБ
#define M_ONNET      3  // МАП включен и транслирует сеть (есть сеть на входе)
#define M_ONCHARGE   4  // МАП включен, транслирует сеть и одновременно заряжает АКБ

// Состояние заряда АКБ (битовые флаги)
#define CHARGE_ILOW   0x01  // Идет заряд малым током (буферный)
#define CHARGE_NEED   0x02  // Необходим заряд АКБ (первая ступень)
#define CHARGE_END    0x04  // Идет вторая ступень заряда
#define CHARGE_UMAX   0x08  // Идет дозаряд постоянным напряжением

// Состояние напряжения на АКБ
#define S_UACC_LOW   0  // Напряжение ниже порога отключения генерации
#define S_UACC_MIN   1  // Напряжение ниже минимально допустимого
#define S_UACC_MED   2  // Напряжение АКБ ниже нормы
#define S_UACC_NORM  3  // Напряжение АКБ в норме
#define S_UACC_MAX   4  // Напряжение АКБ больше напряжения окончания заряда
#define S_UACC_HI    5  // Напряжение АКБ больше максимально допустимого

// Критические ошибки системы
#define RSERRSIS_NONE 0x00  // Нет критических ошибок

// Флаги ЭКО режима или тарифной сети
#define F_ECO_GEN_OFF 0x01  // Необходимо выйти из принудительной генерации
#define F_TARIF_MIN   0x02  // Вступили в зону минимального тарифа

// Ошибки (перегрузки) - после устранения выход в рабочий режим
#define ERRJM_ACC_LOW        0x01  // АКБ полностью разряжен
#define ERRJM_UACC_HI        0x02  // Превышение напряжения на АКБ
#define ERRJM_IACC_HI_CH     0x04  // Ток КЗ по АКБ при заряде
#define ERRJM_IACC_HI        0x08  // Ток КЗ по АКБ
#define ERRJM_NET_RELE       0x10  // Возможно залипло основное реле
#define ERRJM_PNET_KZ        0x20  // Ток КЗ по сети 220В
#define ERRJM_CH_RELE_UOUT_ERR 0x40  // На выходе постороннее напряжение
#define ERRJM_RESET          0x80  // Произошел сброс программы

// Ошибки (перегрузки) - после устранения выход в рабочий режим
#define ERRJ_ACC_DISCH       0x01  // АКБ полностью разряжен
#define ERRJ_POW_ACC_MAX     0x02  // Перегрузка по АКБ
#define ERRJ_POW_ACC_NOMINAL 0x04  // Нагрузка выше номинальной мощности
#define ERRJ_TEMPER          0x08  // Превышение температуры
#define ERRJ_CULLER          0x10  // Вентилятор не крутится
#define ERRJ_MODE            0x40  // Сбой в режиме работы
#define ERRJ_KZ_CH           0x80  // Выключились по многократным КЗ по заряду

// Предупреждения рабочие - не меняют ход работы
#define W_TRANSFER_BUT       0x01  // Нет действия для комбинации кнопок
#define W_NET_LIMIT          0x02  // Сетевое напряжение вышло за пределы
#define W_PULS_OUT           0x04  // Постороннее напряжение на выходной розетке
#define W_PULS_NET           0x08  // Выбросы напряжения в сети
#define W_BUT_ERR            0x10  // Залипла кнопка
#define W_NO_TRANSFER_CHARGE 0x20  // Переход на заряд невозможен
#define W_POW_MAP_OVER_DIZEL 0x40  // Мощность нагрузки за пределами выставленной
#define W_NO_STAB_NET        0x80  // Сеть не стабильна

// Ошибки трехфазной системы, параллельных МАП, BMS и MPPT
#define ERRD_SYNC3FAZE_CONECT  0x01  // Неправильные данные от предыдущей фазы
#define ERRD_SYNC3FAZE_WIN     0x02  // Вышли за окно синхронизации
#define ERRD_I2C_BMS           0x04  // Ошибка I2C для BMS
#define ERRD_I2C_MPPT          0x08  // Ошибка I2C для MPPT
#define ERRD_I2C_VERPO4_MPPT   0x10  // Устаревшая версия ПО MPPT
#define ERRD_SYNC_SLAVE_CONECT 0x20  // Ошибка синхронизации параллельных МАП
#define ERRD_SLAVE_NET_OFF     0x40  // На ведомом МАП нет сети

// Состояние BMS
#define BMS_DISCH_GEN_OFF  0x01  // Сигнал от BMS о Разряде
#define BMS_OVERCH_CH_OFF  0x02  // Сигнал от BMS о ПереЗаряде

// Состояние входов 220В (только для модели DOMINATOR)
#define ACTIV_NET2      0x01  // Активный второй вход
#define FUNET1_NORM     0x02  // Есть сеть на первом входе
#define FUNET2_NORM     0x04  // Есть сеть на втором входе

// Управление реле
#define S_RELE1  0x01  // Состояние управления реле1
#define S_RELE2  0x02  // Состояние управления реле2

// Флаги Pmax
#define PMAX_ON_FULL    0x01  // Зафиксирована нагрузка выше Pmax
#define PMAX_ON_UPLOAD  0x02  // Находимся в подкачке по Pmax

// Основная структура системы МАП
#pragma pack(push, 1)
typedef struct {
	// 0x400 - Режим работы МАП
	uint8_t mode;

	// 0x401 - Зарезервировано
	uint8_t reserved_401;

	// 0x402 - Показывает состояние заряда
	uint8_t status_ch;

	// 0x403 - Флаг записи в EEProm
	struct {
		uint8_t eeprom_write : 1;       // Была запись в EEProm
		uint8_t mode_changed : 1;       // Изменился режим работы
		uint8_t settings_changed : 1;   // Изменили настройки МАП
		uint8_t error_cells_changed : 1; // Изменились ячейки накопители ошибок
		uint8_t time_changed : 1;       // Изменилась ячейка текущего времени
		uint8_t reserved : 3;           // Зарезервировано
	} put_eeprom;

	// 0x404 - Состояние напряжения на АКБ
	uint8_t state_uacc;

	// 0x405 - Напряжение АКБ (старший байт)
	uint8_t uacc_med_vh;

	// 0x406 - Напряжение АКБ (младший байт)
	uint8_t uacc_med_vl;

	// 0x407 - Зарезервировано
	uint8_t reserved_407;

	// 0x408 - Ток по АКБ при генерации или ток заряда
	uint8_t iacc_med_a_2;

	// 0x409 - Текущая мощность нагрузки по АКБ
	uint8_t pload_l;

	// 0x40A - Зарезервировано
	uint8_t reserved_40A;

	// 0x40B - Обратный отсчет задержки переключения с генерации на сеть
	uint8_t t_net_on;

	// 0x40C - Обратный отсчет времени для перехода на заряд
	uint8_t t_charge;

	// 0x40D - Зарезервировано
	uint8_t reserved_40D;

	// 0x40E - Счетчик работы при низком напряжении АКБ
	uint8_t t_acc_disch_old;

	// 0x40F - время работы на перегрузке по номиналу
	uint8_t t_nominal;

	// 0x410 - Обратный отсчет времени работы на перегрузке
	uint8_t t_overload;

	// 0x411 - Обратный отсчет времени простоя после перегрузки
	uint8_t t_off_overload;

	// 0x412-0x41B - Зарезервировано
	uint8_t reserved_412[10];

	// 0x41C - Состояние при перегрузках (генерация приостанавливается)
	struct {
		uint8_t ft_ia_cc_over : 1;      // Отключение по перегрузке по току АКБ
		uint8_t ft_ia_cc_chkz : 1;      // Отключение по перегрузке по току АКБ во время заряда
		uint8_t ft_uacc_low : 1;        // Отключение по критически низкому напряжению АКБ
		uint8_t ft_culer : 1;           // Отключение по неисправности вентилятора
		uint8_t ft_nominal_off : 1;     // Отключение по мощности выше номинальной более 30мин
		uint8_t ft_acc_disch_off : 1;   // Отключение по полному разряду АКБ
		uint8_t ft_tmax_off : 1;        // Отключение по выходу за пределы датчика температуры
		uint8_t ft_ia_cc_off : 1;       // Полное отключение по многократным перегрузкам по АКБ
	} f_acc_over;

	// 0x41D - Состояние при перегрузках по сети 220В
	struct {
		uint8_t ft_uout_err : 1;        // Отключение генерации - постороннее напряжение или неисправное реле
		uint8_t ft_pnet_over : 1;       // Переход на генерацию - перегрузка по сети
		uint8_t reserved : 1;           // Зарезервировано
		uint8_t ft_pnet_off : 1;        // Выключение по многократным перегрузкам по сети
		uint8_t reserved2 : 4;          // Зарезервировано
	} f_net_over;

	// 0x41E-0x421 - Зарезервировано
	uint8_t reserved_41E[4];

	// 0x422 - Напряжение сети
	uint8_t unet;

	// 0x423 - Ток отбираемый от сети
	uint8_t inet;

	// 0x424 - Мощность отбираемая от сети
	uint8_t pnet_l;

	// 0x425 - Частота напряжения в сети
	uint8_t tfnet;

	// 0x426 - Частота напряжения на выходе во время генерации
	uint8_t thfmap;

	// 0x427 - Напряжение на выходе во время генерации
	uint8_t uoutmed;

	// 0x428 - Частота вышла за пределы
	uint8_t tfnet_limit;

	// 0x429 - Напряжение вышло за пределы
	uint8_t unet_limit;

	// 0x42A - Критические ошибки системы
	uint8_t rserr_sis;

	// 0x42B - Ошибки (перегрузки)
	uint8_t rserr_jobm;

	// 0x42C - Ошибки (перегрузки)
	uint8_t rserr_job;

	// 0x42D - Предупреждения
	uint8_t rs_warning;

	// 0x42E - Температура от внешнего датчика (АКБ)
	uint8_t temp_grad0;

	// 0x42F - Температура датчика тора (DOMINATOR)
	uint8_t temp_grad1;

	// 0x430 - Температура датчика транзисторов
	uint8_t temp_grad2;

	// 0x431 - Более точное значение тока сети
	uint8_t inet_16_4;

	// 0x432 - Более точное значение тока по АКБ (младший байт)
	uint8_t iacc_med_a_u16_l;

	// 0x433 - Более точное значение тока по АКБ (старший байт)
	uint8_t iacc_med_a_u16_h;

	// 0x434-0x438 - Зарезервировано
	uint8_t reserved_434[5];

	// 0x439 - Служебная ячейка (причина сброса)
	uint8_t rcon_img;

	// 0x43A-0x43B - Зарезервировано
	uint8_t reserved_43A[2];

	// 0x43C - Состояние датчиков температуры
	struct {
		uint8_t t_okr : 1;    // Внешний датчик температуры (АКБ) отсутствует
		uint8_t t_tor : 1;    // Датчик температуры тора отсутствует
		uint8_t t_rad : 1;    // Датчик температуры транзисторов отсутствует
		uint8_t reserved : 5; // Зарезервировано
	} temp_off;

	// 0x43D-0x43E - Зарезервировано
	uint8_t reserved_43D[2];

	// 0x43F - Максимальное напряжение заряда с поправкой по температуре
	uint8_t e_lcd_uacc_ch_max;

	// 0x440 - Буферное напряжение заряда с поправкой по температуре
	uint8_t e_lcd_uacc_ch_buf;

	// 0x441 - Счетчик задержки перехода из ЭКО режима
	uint8_t t_charge_need_eco;

	// 0x442-0x446 - Зарезервировано
	uint8_t reserved_442[5];

	// 0x447 - Ошибки трехфазной системы
	uint8_t rserr_dop;

	// 0x448 - Зарезервировано
	uint8_t reserved_448;

	// 0x449 - Частота предыдущей фазы
	uint8_t thfmap_sync;

	// 0x44A - Зарезервировано
	uint8_t reserved_44A;

	// 0x44B - Счетчик минут текущего времени
	uint8_t time_cyr_minut;

	// 0x44C - Состояние BMS
	uint8_t bms;

	// 0x44D - Статистика потребления от сети (младший байт)
	uint8_t m_powhour_net_l;

	// 0x44E - Статистика потребления от сети (средний байт)
	uint8_t m_powhour_net_h;

	// 0x44F - Статистика потребления от сети (старший байт)
	uint8_t m_powhour_net_hh;

	// 0x450 - Статистика потребления от АКБ (младший байт)
	uint8_t m_powhour_map_l;

	// 0x451 - Статистика потребления от АКБ (средний байт)
	uint8_t m_powhour_map_h;

	// 0x452 - Статистика потребления от АКБ (старший байт)
	uint8_t m_powhour_map_hh;

	// 0x453 - Статистика заряда АКБ от сети (младший байт)
	uint8_t m_powhour_map_charge_l;

	// 0x454 - Статистика заряда АКБ от сети (средний байт)
	uint8_t m_powhour_map_charge_h;

	// 0x455 - Статистика заряда АКБ от сети (старший байт)
	uint8_t m_powhour_map_charge_hh;

	// 0x456 - Дополнительный байт мощности нагрузки
	uint8_t pload_h;

	// 0x457 - Дополнительный байт мощности сети
	uint8_t pnet_h;

	// 0x458 - Скорость вращения вентилятора
	uint8_t culer_spead;

	// 0x459-0x47F - Зарезервировано
	uint8_t reserved_459[0x27];

	// 0x480-0x49F - Напряжение банок BMS (младшие байты)
	uint8_t bms_cells_uakb_cell_l[32];

	// 0x4A0-0x4BF - Напряжение банок BMS (старшие байты)
	uint8_t bms_cells_uakb_cell_h[32];

	// 0x4C0-0x4DF - Температура банок BMS
	uint8_t takb_cell[32];

	// 0x4E0-0x4FF - Ток разряда банок
	uint8_t q_cell[32];

	// 0x500-0x51F - Зарезервировано
	uint8_t reserved_500[0x20];

	// 0x520 - Оптимизированное напряжение АКБ (младший байт)
	uint8_t uacc_optim_vl;

	// 0x521 - Оптимизированное напряжение АКБ (старший байт)
	uint8_t uacc_optim_vh;

	// 0x522 - Альтернативное напряжение АКБ (точное, младший байт)
	uint8_t uacc_med_vs_100l;

	// 0x523 - Альтернативное напряжение АКБ (точное, старший байт)
	uint8_t uacc_med_vs_100h;

	// 0x524 - Состояние MPPT контроллера
	uint8_t mppt_to_ch;

	// 0x525-0x526 - Зарезервировано
	uint8_t reserved_525[2];

	// 0x527 - Состояние входов 220В (DOMINATOR)
	uint8_t flag_unet2;

	// 0x528 - Ток фазы 1 по АКБ (младший байт)
	uint8_t i_akb_map_faz1l;

	// 0x529 - Ток фазы 1 по АКБ (старший байт)
	uint8_t i_akb_map_faz1h;

	// 0x52A - Ток фазы 2 по АКБ (младший байт)
	uint8_t i_akb_map_faz2l;

	// 0x52B - Ток фазы 2 по АКБ (старший байт)
	uint8_t i_akb_map_faz2h;

	// 0x52C - Ток фазы 3 по АКБ (младший байт)
	uint8_t i_akb_map_faz3l;

	// 0x52D - Ток фазы 3 по АКБ (старший байт)
	uint8_t i_akb_map_faz3h;

	// 0x52E - Счетчик работы при низком напряжении АКБ (младший байт)
	uint8_t t_acc_disch_l;

	// 0x52F - Счетчик работы при низком напряжении АКБ (старший байт)
	uint8_t t_acc_disch_h;

	// 0x530-0x53F - Ток MPPT (младшие байты)
	uint8_t mppt_i_akb_mppt_l[16];

	// 0x540-0x54F - Ток MPPT (старшие байты)
	uint8_t mppt_i_akb_mppt_h[16];

	// 0x550-0x55F - Температура MPPT
	uint8_t mppt_takb_mppt[16];

	// 0x560-0x56F - Зарезервировано (оставшееся место для MPPT)
	uint8_t reserved_560[16];

	// 0x570-0x581 - Зарезервировано
	uint8_t reserved_570[0x12];

	// 0x582 - Счетчик времени в ЭКО режиме (младший байт)
	uint8_t tch_eco_l;

	// 0x583 - Счетчик времени в ЭКО режиме (старший байт)
	uint8_t tch_eco_h;

	// 0x584 - Зарезервировано
	uint8_t reserved_584;

	// 0x585 - Флаг ЭКО режима
	uint8_t flag_neton_eco;

	// 0x586 - Состояние дополнительных реле
	uint8_t status_reledop;

	// 0x587 - Знак мощности сети (для ПО >= v25.4d)
	uint8_t pnet_sign_p;

	// 0x588 - Напряжение окончания заряда с коррекцией по температуре (младший байт)
	uint8_t lcd_uacc_ch_max_s_temp_l;

	// 0x589 - Напряжение окончания заряда с коррекцией по температуре (старший байт)
	uint8_t lcd_uacc_ch_max_s_temp_h;

	// 0x58A - Напряжение поддержания заряда с коррекцией по температуре (младший байт)
	uint8_t lcd_uacc_chbuf_s_temp_l;

	// 0x58B - Напряжение поддержания заряда с коррекцией по температуре (старший байт)
	uint8_t lcd_uacc_chbuf_s_temp_h;

	// 0x58C - Флаги Pmax
	uint8_t pmax_on;

	// 0x58D - Полный разряд по Pmax
	uint8_t pmax_gen_disch;

	// 0x58E-0x591 - Зарезервировано
	uint8_t reserved_58E[4];

	// 0x592-0x595 - Знаковый счетчик кВт.ч от сети
	uint8_t m_powhour_net_sign[4];

	// 0x596-0x599 - Зарезервировано
	uint8_t reserved_596[4];

	// 0x59A - Текущая мощность сети (более точная, младший байт)
	uint8_t pnet_8_l;

	// 0x59B - Текущая мощность сети (более точная, старший байт)
	uint8_t pnet_8_h;

	// 0x59C-0x59D - Зарезервировано
	uint8_t reserved_59C[2];

	// 0x59E - Текущая мощность нагрузки (более точная, младший байт)
	uint8_t pload_8_l;

	// 0x59F - Текущая мощность нагрузки (более точная, старший байт)
	uint8_t pload_8_h;

} MAP_System_t;
#pragma pack(pop)

// Макросы для удобства работы с данными
#define GET_UACC_VOLTAGE(sys) (((sys)->uacc_med_vh << 8) | (sys)->uacc_med_vl) / 10.0f
#define GET_PLOAD_WATT(sys) (((sys)->pload_h << 8) | (sys)->pload_l) * 100
#define GET_PNET_WATT(sys) (((sys)->pnet_h << 8) | (sys)->pnet_l) * 100
#define GET_UACC_OPTIM_VOLTAGE(sys) (((sys)->uacc_optim_vh << 8) | (sys)->uacc_optim_vl) / 10.0f
#define GET_UACC_MED_VS_VOLTAGE(sys) (((sys)->uacc_med_vs_100h << 8) | (sys)->uacc_med_vs_100l) / 100.0f
#define GET_NET_VOLTAGE(sys) ((sys)->unet == 0 ? 0 : (sys)->unet + 100)
#define GET_OUT_VOLTAGE(sys) ((sys)->uoutmed == 0 ? 0 : (sys)->uoutmed + 100)
#define GET_BMS_CELL_VOLTAGE(sys, idx) ((((sys)->bms_cells_uakb_cell_h[idx] & 0x7F) << 8) | (sys)->bms_cells_uakb_cell_l[idx]) / 100.0f
#define GET_BMS_CELL_TEMP(sys, idx) ((int8_t)((sys)->takb_cell[idx]) - 50)
#define GET_IACC_AMP(sys) ((((sys)->i_akb_map_faz1h & 0x7F) << 8) | (sys)->i_akb_map_faz1l) / 10.0f

// Макросы для проверки флагов
#define IS_MODE_OFF(sys)              ((sys)->mode == M_OFF)
#define IS_MODE_OFFNET(sys)           ((sys)->mode == M_OFFNET)
#define IS_MODE_ON(sys)               ((sys)->mode == M_ON)
#define IS_MODE_ONNET(sys)            ((sys)->mode == M_ONNET)
#define IS_MODE_ONCHARGE(sys)         ((sys)->mode == M_ONCHARGE)

#define IS_CHARGE_ILOW(sys)           ((sys)->status_ch & CHARGE_ILOW)
#define IS_CHARGE_NEED(sys)           ((sys)->status_ch & CHARGE_NEED)
#define IS_CHARGE_END(sys)            ((sys)->status_ch & CHARGE_END)
#define IS_CHARGE_UMAX(sys)           ((sys)->status_ch & CHARGE_UMAX)

#define IS_STATE_UACC_LOW(sys)        ((sys)->state_uacc == S_UACC_LOW)
#define IS_STATE_UACC_MIN(sys)        ((sys)->state_uacc == S_UACC_MIN)
#define IS_STATE_UACC_MED(sys)        ((sys)->state_uacc == S_UACC_MED)
#define IS_STATE_UACC_NORM(sys)       ((sys)->state_uacc == S_UACC_NORM)
#define IS_STATE_UACC_MAX(sys)        ((sys)->state_uacc == S_UACC_MAX)
#define IS_STATE_UACC_HI(sys)         ((sys)->state_uacc == S_UACC_HI)

#define HAS_ERRJM_ACC_LOW(sys)        ((sys)->rserr_jobm & ERRJM_ACC_LOW)
#define HAS_ERRJM_UACC_HI(sys)        ((sys)->rserr_jobm & ERRJM_UACC_HI)
#define HAS_ERRJM_IACC_HI_CH(sys)     ((sys)->rserr_jobm & ERRJM_IACC_HI_CH)
#define HAS_ERRJM_IACC_HI(sys)        ((sys)->rserr_jobm & ERRJM_IACC_HI)
#define HAS_ERRJM_NET_RELE(sys)       ((sys)->rserr_jobm & ERRJM_NET_RELE)
#define HAS_ERRJM_PNET_KZ(sys)        ((sys)->rserr_jobm & ERRJM_PNET_KZ)
#define HAS_ERRJM_CH_RELE_UOUT_ERR(sys) ((sys)->rserr_jobm & ERRJM_CH_RELE_UOUT_ERR)
#define HAS_ERRJM_RESET(sys)          ((sys)->rserr_jobm & ERRJM_RESET)

#define HAS_ERRJ_ACC_DISCH(sys)       ((sys)->rserr_job & ERRJ_ACC_DISCH)
#define HAS_ERRJ_POW_ACC_MAX(sys)     ((sys)->rserr_job & ERRJ_POW_ACC_MAX)
#define HAS_ERRJ_POW_ACC_NOMINAL(sys) ((sys)->rserr_job & ERRJ_POW_ACC_NOMINAL)
#define HAS_ERRJ_TEMPER(sys)          ((sys)->rserr_job & ERRJ_TEMPER)
#define HAS_ERRJ_CULLER(sys)          ((sys)->rserr_job & ERRJ_CULLER)
#define HAS_ERRJ_MODE(sys)            ((sys)->rserr_job & ERRJ_MODE)
#define HAS_ERRJ_KZ_CH(sys)           ((sys)->rserr_job & ERRJ_KZ_CH)

#define HAS_WARNING_TRANSFER_BUT(sys)       ((sys)->rs_warning & W_TRANSFER_BUT)
#define HAS_WARNING_NET_LIMIT(sys)          ((sys)->rs_warning & W_NET_LIMIT)
#define HAS_WARNING_PULS_OUT(sys)           ((sys)->rs_warning & W_PULS_OUT)
#define HAS_WARNING_PULS_NET(sys)           ((sys)->rs_warning & W_PULS_NET)
#define HAS_WARNING_BUT_ERR(sys)            ((sys)->rs_warning & W_BUT_ERR)
#define HAS_WARNING_NO_TRANSFER_CHARGE(sys) ((sys)->rs_warning & W_NO_TRANSFER_CHARGE)
#define HAS_WARNING_POW_MAP_OVER_DIZEL(sys) ((sys)->rs_warning & W_POW_MAP_OVER_DIZEL)
#define HAS_WARNING_NO_STAB_NET(sys)        ((sys)->rs_warning & W_NO_STAB_NET)

#define HAS_ERRD_SYNC3FAZE_CONECT(sys)  ((sys)->rserr_dop & ERRD_SYNC3FAZE_CONECT)
#define HAS_ERRD_SYNC3FAZE_WIN(sys)     ((sys)->rserr_dop & ERRD_SYNC3FAZE_WIN)
#define HAS_ERRD_I2C_BMS(sys)           ((sys)->rserr_dop & ERRD_I2C_BMS)
#define HAS_ERRD_I2C_MPPT(sys)          ((sys)->rserr_dop & ERRD_I2C_MPPT)
#define HAS_ERRD_I2C_VERPO4_MPPT(sys)   ((sys)->rserr_dop & ERRD_I2C_VERPO4_MPPT)
#define HAS_ERRD_SYNC_SLAVE_CONECT(sys) ((sys)->rserr_dop & ERRD_SYNC_SLAVE_CONECT)
#define HAS_ERRD_SLAVE_NET_OFF(sys)     ((sys)->rserr_dop & ERRD_SLAVE_NET_OFF)

#define IS_BMS_DISCH_GEN_OFF(sys)   ((sys)->bms & BMS_DISCH_GEN_OFF)
#define IS_BMS_OVERCH_CH_OFF(sys)   ((sys)->bms & BMS_OVERCH_CH_OFF)

#define IS_ACTIV_NET2(sys)      ((sys)->flag_unet2 & ACTIV_NET2)
#define IS_FUNET1_NORM(sys)     ((sys)->flag_unet2 & FUNET1_NORM)
#define IS_FUNET2_NORM(sys)     ((sys)->flag_unet2 & FUNET2_NORM)

#define IS_S_RELE1(sys)         ((sys)->status_reledop & S_RELE1)
#define IS_S_RELE2(sys)         ((sys)->status_reledop & S_RELE2)

#define IS_PMAX_ON_FULL(sys)    ((sys)->pmax_on & PMAX_ON_FULL)
#define IS_PMAX_ON_UPLOAD(sys)  ((sys)->pmax_on & PMAX_ON_UPLOAD)

#define IS_ECO_GEN_OFF(sys)     ((sys)->flag_neton_eco & F_ECO_GEN_OFF)
#define IS_TARIF_MIN(sys)       ((sys)->flag_neton_eco & F_TARIF_MIN)

inline static const char* get_system_mode(const MAP_System_t *map_sys) {
	switch (map_sys->mode) {
		case M_OFF:      return "Off";
		case M_OFFNET:   return "Off+Net";
		case M_ON:       return "On";
		case M_ONNET:    return "On+Net";
		case M_ONCHARGE: return "Charging+Net";
		default:         return "Unknown";
	}
}

inline static const char* get_charge_mode(const MAP_System_t *map_sys) {
	 if (!IS_MODE_ONCHARGE(map_sys))
		return "NotCh";
	else if (IS_CHARGE_ILOW(map_sys))
		return "Ilow";
	else if (IS_CHARGE_UMAX(map_sys))
		return "Umax";
	else if (IS_CHARGE_END(map_sys))
		return "End";
	else if (IS_CHARGE_NEED(map_sys))
		return "Bulk";
	return "Err";
}

inline static const char* get_battery_state(const MAP_System_t *map_sys) {
	switch (map_sys->state_uacc) {
		case S_UACC_LOW:    return "Low";
		case S_UACC_MIN:    return "Min";
		case S_UACC_MED:    return "Med";
		case S_UACC_NORM:   return "Norm";
		case S_UACC_MAX:    return "Max";
		case S_UACC_HI:     return "Hi";
		default:            return "Unknown";
	}
}
extern int format_map_system_warnings(const MAP_System_t *map_sys, char *buffer, size_t buffer_size);
extern int format_map_system_errors(const MAP_System_t *map_sys, char *buffer, size_t buffer_size); 
#define EPROM_START	0x0
#define EPROM_SIZE	0x3FF

#define RAM_START	0x400
/* XXX should from ROM */
#define RAM_SIZE	0x3FF

#define conv_u16(h,l)	(((h) << 8) + l)
#define conv_ram_u16(h,l)	((map_ram[(h)] << 8) + map_ram[(l)])

enum MAP_SIN_CMD {
	READ_CMD  = 'r',
	WRITE_CMD = 'w',
	ERROR_CMD = 'e',
	OUT_CMD   = 'o',
};


extern uint16_t fw_ver; // needs for conditional

extern uint8_t *epprom;
extern bool epprom_valid; // set this to false to refresh ROM

extern int map_epprom_read(int fd);

extern uint8_t *map_ram;
extern bool ram_valid; // set this to false to refresh ROM

extern int map_ram_read(int fd);
extern int
map_read_answer(int fd, uint8_t *data, uint16_t size);
extern int
map_send_cmd(int fd, enum MAP_SIN_CMD cmd, uint16_t addr, uint16_t size, void *ptr);

extern int print_map_system_info(const MAP_System_t* map_sys, char* buffer, size_t size);

#endif // MAP_SYSTEM_H
