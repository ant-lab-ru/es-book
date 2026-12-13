#include "clock/clock.h"

#include <stdio.h>

enum { SECONDS_PER_DAY = 86400 };

static const time_pif_t *clock_time = NULL;
static int64_t set_seconds = 0;
static uint64_t set_ms = 0;
static bool is_set = false;

static const char *const weekdays[] = {"Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Вс"};

static bool leap_year(uint32_t year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static uint8_t days_in_month(uint32_t year, uint32_t month)
{
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return month == 2 && leap_year(year) ? 29 : days[month - 1];
}

static int64_t days_from_civil(int64_t year, int64_t month, int64_t day)
{
    year -= month <= 2;
    int64_t era = (year >= 0 ? year : year - 399) / 400;
    int64_t year_of_era = year - era * 400;
    int64_t day_of_year = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    int64_t day_of_era = year_of_era * 365 + year_of_era / 4 - year_of_era / 100 + day_of_year;
    return era * 146097 + day_of_era - 719468;
}

static void civil_from_days(int64_t days, clock_datetime_t *datetime)
{
    days += 719468;
    int64_t era = (days >= 0 ? days : days - 146096) / 146097;
    int64_t day_of_era = days - era * 146097;
    int64_t year_of_era = (day_of_era - day_of_era / 1460 + day_of_era / 36524 - day_of_era / 146096) / 365;
    int64_t day_of_year = day_of_era - (365 * year_of_era + year_of_era / 4 - year_of_era / 100);
    int64_t month_index = (5 * day_of_year + 2) / 153;
    int64_t month = month_index + (month_index < 10 ? 3 : -9);
    datetime->day = (uint8_t)(day_of_year - (153 * month_index + 2) / 5 + 1);
    datetime->month = (uint8_t)month;
    datetime->year = (uint16_t)(year_of_era + era * 400 + (month <= 2));
}

void clock_init(const time_pif_t *time)
{
    clock_time = time;
    is_set = false;
}

bool clock_set(const clock_datetime_t *datetime)
{
    if (clock_time == NULL || datetime == NULL ||
        datetime->year < 1970 || datetime->year > 9999 ||
        datetime->month < 1 || datetime->month > 12 ||
        datetime->day < 1 || datetime->day > days_in_month(datetime->year, datetime->month) ||
        datetime->hour > 23 || datetime->minute > 59 || datetime->second > 59)
        return false;

    int64_t days = days_from_civil(datetime->year, datetime->month, datetime->day);
    set_seconds = days * SECONDS_PER_DAY + datetime->hour * 3600 + datetime->minute * 60 + datetime->second;
    set_ms = clock_time->now_ms(clock_time->context);
    is_set = true;
    return true;
}

bool clock_get(clock_datetime_t *datetime)
{
    if (!is_set || datetime == NULL)
        return false;

    uint64_t elapsed = (clock_time->now_ms(clock_time->context) - set_ms) / 1000u;
    int64_t seconds = set_seconds + (int64_t)elapsed;
    int64_t days = seconds / SECONDS_PER_DAY;
    int64_t of_day = seconds % SECONDS_PER_DAY;

    civil_from_days(days, datetime);
    datetime->hour = (uint8_t)(of_day / 3600);
    datetime->minute = (uint8_t)(of_day / 60 % 60);
    datetime->second = (uint8_t)(of_day % 60);
    datetime->weekday = (uint8_t)((days + 3) % 7);
    return true;
}

void clock_format(const clock_datetime_t *datetime, char *date, size_t date_size,
                  char *time, size_t time_size)
{
    snprintf(date, date_size, "%02u.%02u.%04u %s", datetime->day, datetime->month,
             datetime->year, weekdays[datetime->weekday]);
    snprintf(time, time_size, "%02u:%02u:%02u", datetime->hour, datetime->minute,
             datetime->second);
}
