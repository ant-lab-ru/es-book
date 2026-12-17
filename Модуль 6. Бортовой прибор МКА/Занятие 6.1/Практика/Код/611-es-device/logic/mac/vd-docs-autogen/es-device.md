# Прибор es-device

Файл сгенерирован из описания прибора. Не редактировать.

|  | сколько |
|---|---|
| перечисления | 0 |
| структуры | 1 |
| параметры | 12 |
| действия | 4 |
| данные параметров, байт | 827 |

## Структуры

### countlog_cell_t

Размер данных 10 байт, `sizeof` 10.

| поле | тип | комментарий |
|---|---|---|
| `module[4]` | `char` |  |
| `code` | `int16_t` |  |
| `count` | `uint16_t` |  |
| `level` | `uint8_t` |  |
| `reserved` | `uint8_t` |  |

## Параметры

| индекс | имя | атрибут | тип | байт | комментарий |
|---|---|---|---|---|---|
| 0 | `temperature_c` | `ro` | `float` | 4 | температура, °C (BME280) |
| 1 | `pressure_pa` | `ro` | `float` | 4 | давление, Па (BME280) |
| 2 | `humidity_pct` | `ro` | `float` | 4 | относительная влажность, % (BME280) |
| 3 | `sensor_valid` | `ro` | `bool` | 1 | BME280 отвечает, измерения достоверны |
| 4 | `led_period_ms` | `rw` | `uint16_t` | 2 | период мигания светодиода, мс, 50..5000; телекоманда СБК |
| 5 | `tc_count` | `ro` | `uint32_t` | 4 | принято телекоманд с включения |
| 6 | `elog_countlog[20]` | `ro` | [`countlog_cell_t`](#countlog-cell-t) | 200 |  |
| 7 | `elog_errors[20]` | `ro` | [`countlog_cell_t`](#countlog-cell-t) | 200 |  |
| 8 | `elog_warns[20]` | `ro` | [`countlog_cell_t`](#countlog-cell-t) | 200 |  |
| 9 | `elog_events[20]` | `ro` | [`countlog_cell_t`](#countlog-cell-t) | 200 |  |
| 10 | `elog_errors_count` | `ro` | `uint32_t` | 4 |  |
| 11 | `elog_warns_count` | `ro` | `uint32_t` | 4 |  |

## Действия

| индекс | имя | аргументы | ответ | комментарий |
|---|---|---|---|---|
| 0 | `elog_delete_countlog` | — | `uint32_t count` | delete countlog |
| 1 | `elog_delete_errors` | — | `uint32_t count` | delete errors from countlog |
| 2 | `elog_delete_warns` | — | `uint32_t count` | delete warns from countlog |
| 3 | `elog_set_timelog_level` | `uint8_t level` | — |  |
