#ifndef BME280_DRIVER_H
#define BME280_DRIVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @file
 *  Первой вызывают bme280_init(). Для остальных операций sensor == NULL
 *  даёт BAD_ARGUMENT, затем проверяется _init. При сброшенном _init вызов
 *  возвращает NOT_INITIALIZED без обмена и без изменения выходных данных.
 *  В учебной сборке после этих проверок заглушка возвращает UNIMPLEMENTED.
 *  Ниже для каждой операции описаны исходы её готовой реализации.
 */

/** Результат операции драйвера. */
enum bme280_status {
    /** Операция выполнена успешно. */
    BME280_OK,

    /** Некорректные аргументы или настройки не готовы для измерения. */
    BME280_BAD_ARGUMENT,

    /** Функция платформы сообщила о сбое обмена с устройством. */
    BME280_IO_ERROR,

    /** Прочитан идентификатор устройства, отличный от 0x60. */
    BME280_WRONG_DEVICE,

    /** Истёк срок ожидания готовности после сброса или измерения. */
    BME280_TIMEOUT,

    /** В этой учебной сборке функция пока реализована заглушкой. */
    BME280_UNIMPLEMENTED,

    /** Инициализация ещё не выполнялась или последняя попытка не удалась. */
    BME280_NOT_INITIALIZED
};

/** Результат операции драйвера. */
typedef enum bme280_status bme280_status_t;

/** Прочитать length байтов начиная с регистра reg.
 *  @param[in] interface Данные подключения выбранного датчика.
 *  @param[in] reg Номер первого регистра BME280.
 *  @param[out] buffer Буфер вместимостью length байтов. При сбое возможна частичная запись.
 *  @param[in] length Число байтов для чтения.
 *  Вернуть true только после полного обмена за ограниченное время.
 */
typedef bool (*bme280_read_fn)(void *interface, uint8_t reg,
                               uint8_t *buffer, size_t length);

/** Передать reg, затем size байтов data в заданном порядке.
 *  @param[in] interface Данные подключения выбранного датчика.
 *  @param[in] reg Номер первого регистра BME280.
 *  @param[in] data Байты, которые нужно передать вслед за reg.
 *  @param[in] size Число байтов в data.
 *  Вернуть true только после полного обмена за ограниченное время.
 */
typedef bool (*bme280_write_fn)(void *interface, uint8_t reg,
                                const uint8_t *data, size_t size);

/** Монотонные часы платформы в микросекундах.
 *  @param[in] interface Данные платформы из контекста датчика.
 */
typedef uint64_t (*bme280_time_us_fn)(void *interface);

/** Вывести сообщение за ограниченное время. Строка доступна до возврата.
 *  @param[in] interface Данные платформы из контекста датчика.
 *  @param[in] message Строка с завершающим нулём, доступная до возврата.
 */
typedef void (*bme280_log_fn)(void *interface, const char *message);

/** Заводские коэффициенты экземпляра. Имена соответствуют BME280 Datasheet. */
struct bme280_calibration {
    uint16_t dig_T1;
    int16_t dig_T2, dig_T3;
    uint16_t dig_P1;
    int16_t dig_P2, dig_P3, dig_P4, dig_P5;
    int16_t dig_P6, dig_P7, dig_P8, dig_P9;
    uint8_t dig_H1;
    int16_t dig_H2;
    uint8_t dig_H3;
    int16_t dig_H4, dig_H5;
    int8_t dig_H6;
};

/** Заводские коэффициенты экземпляра. Имена соответствуют BME280 Datasheet. */
typedef struct bme280_calibration bme280_calibration_t;

/** Один датчик. Инициализировать структуру нулями, затем задать платформу.
 *  Все вызовы к экземпляру выполняются последовательно. */
struct bme280 {
    /** Передаётся без изменений каждой функции платформы. */
    void *interface;
    bme280_read_fn read;
    bme280_write_fn write;
    bme280_time_us_fn time_us;
    /** При NULL драйвер пропускает вывод диагностики. */
    bme280_log_fn log;

    /** Служебные поля. После создания их заполняет только драйвер. */
    bool _init;  /**< Последняя init завершилась успешно. */
    bme280_calibration_t calibration;
    bool ready;  /**< Сохранена настройка для функций измерения. */
};

/** Один датчик. Инициализировать структуру нулями, затем задать платформу.
 *  Все вызовы к экземпляру выполняются последовательно. */
typedef struct bme280 bme280_t;

/** Отсчёты одного измерения в кодах АЦП. */
struct bme280_raw {
    uint32_t temperature;  /**< 20 бит. */
    uint32_t pressure;     /**< 20 бит. */
    uint16_t humidity;     /**< 16 бит. */
};

/** Отсчёты одного измерения в кодах АЦП. */
typedef struct bme280_raw bme280_raw_t;

/** Компенсированные значения одного измерения. */
struct bme280_sample {
    int32_t temperature_centi_c;  /**< Сотые доли градуса Цельсия. */
    uint32_t pressure_pa;         /**< Паскали. */
    uint32_t humidity_milli_pct;  /**< Тысячные доли процента влажности. */
};

/** Компенсированные значения одного измерения. */
typedef struct bme280_sample bme280_sample_t;

/** Прочитать регистр или блок. Требует успешной init, сохраняет ready.
 *  @param[in] sensor Контекст датчика с заданной функцией read.
 *  @param[in] reg Номер первого регистра BME280.
 *  @param[out] buffer Буфер вместимостью не менее length байтов.
 *  @param[in] length Число байтов для чтения, от 1 до (0x100 - reg).
 *  @retval BME280_NOT_INITIALIZED Отсутствует успешная init.
 *  @retval BME280_OK Получены все length байтов начиная с reg.
 *  @retval BME280_BAD_ARGUMENT sensor, read или buffer равен NULL,
 *          length равен нулю либо диапазон выходит за адрес 0xff.
 *  @retval BME280_IO_ERROR Сбой чтения. Содержимое буфера отбросить.

 */
bme280_status_t bme280_read_reg(bme280_t *sensor, uint8_t reg,
                                uint8_t *buffer, size_t length);

/** Записать один байт. Требует успешной init.
 *  @param[in,out] sensor Контекст датчика с заданной функцией write.
 *  @param[in] reg Номер регистра BME280 для записи.
 *  @param[in] value Байт для записи в reg.
 *  @retval BME280_NOT_INITIALIZED Отсутствует успешная init.
 *  @retval BME280_OK Платформа передала value в регистр reg.
 *  @retval BME280_BAD_ARGUMENT sensor или write равен NULL.
 *  @retval BME280_IO_ERROR Платформа сообщила о сбое.
 *  @post При попытке обмена ready сброшен. Перед измерением вызвать init.

 */
bme280_status_t bme280_write_reg(bme280_t *sensor, uint8_t reg,
                                 uint8_t value);

/** Проверить ID. Требует успешной init, сохраняет ready.
 *  @param[in] sensor Контекст проверяемого датчика с заданной функцией read.
 *  @retval BME280_NOT_INITIALIZED Отсутствует успешная init.
 *  @retval BME280_OK Прочитан ID 0x60.
 *  @retval BME280_BAD_ARGUMENT sensor или read равен NULL.
 *  @retval BME280_IO_ERROR Сбой чтения ID.
 *  @retval BME280_WRONG_DEVICE Прочитан другой ID.

 */
bme280_status_t bme280_check_id(bme280_t *sensor);

/** Проверить ID, сбросить датчик, считать коэффициенты и настроить каналы.
 *  @param[in,out] sensor Контекст с функциями read, write и time_us. Здесь драйвер сохраняет коэффициенты и признак готовности.
 *  @retval BME280_OK Все три канала настроены, датчик в режиме сна,
 *          коэффициенты сохранены, _init и ready установлены.
 *  @retval BME280_BAD_ARGUMENT Отсутствует sensor, read, write или time_us.
 *  @retval BME280_WRONG_DEVICE Прочитан другой ID.
 *  @retval BME280_IO_ERROR Сбой обмена.
 *  @retval BME280_TIMEOUT Истёк срок ожидания готовности после сброса.
 *  @note Блокирующая операция. Допускает повторный вызов. При входе для любого действительного
 *        контекста сбрасывает _init и ready. При ошибке оба остаются сброшены.

 */
bme280_status_t bme280_init(bme280_t *sensor);

/** Запустить разовое измерение, дождаться готовности и прочитать отсчёты.
 *  @param[in,out] sensor Готовый экземпляр. При сбое обмена или тайм-ауте драйвер сбрасывает ready.
 *  @param[out] out Структура для трёх отсчётов одного цикла.
 *  @retval BME280_NOT_INITIALIZED Отсутствует успешная init.
 *  @retval BME280_OK В *out одна свежая выборка, датчик в режиме сна.
 *  @retval BME280_BAD_ARGUMENT Отсутствует sensor, out, read, write
 *          или time_us либо экземпляр не готов к измерению.
 *  @retval BME280_IO_ERROR Сбой обмена, требуется повторная init.
 *  @retval BME280_TIMEOUT Измерение не завершилось в отведённое время,
 *          требуется повторная init.
 *  @note Блокирует до получения результата или ошибки. При ошибке
 *        сохраняет прежнее содержимое выходной структуры.

 */
bme280_status_t bme280_measure_raw(bme280_t *sensor, bme280_raw_t *out);

/** Запустить одно новое измерение и применить коэффициенты экземпляра.
 *  @param[in,out] sensor Готовый экземпляр с коэффициентами этого датчика. При сбое обмена или тайм-ауте драйвер сбрасывает ready.
 *  @param[out] out Структура для трёх величин в единицах типа bme280_sample_t.
 *  @retval BME280_NOT_INITIALIZED Отсутствует успешная init.
 *  @retval BME280_OK В *out три физические величины одного цикла,
 *          датчик в режиме сна.
 *  @retval BME280_BAD_ARGUMENT Отсутствует sensor, out, read, write
 *          или time_us либо экземпляр не готов к измерению.
 *  @retval BME280_IO_ERROR Сбой обмена, требуется повторная init.
 *  @retval BME280_TIMEOUT Измерение не завершилось в отведённое время,
 *          требуется повторная init.
 *  @note Блокирующая операция. При ошибке сохраняет прежнее содержимое
 *        выходной структуры.

 */
bme280_status_t bme280_measure(bme280_t *sensor, bme280_sample_t *out);

#endif /* BME280_DRIVER_H */
