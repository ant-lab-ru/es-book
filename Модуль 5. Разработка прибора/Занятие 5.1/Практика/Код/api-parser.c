#include "api-parser/api-parser.h"

static bool read_number(const char *text, size_t digits, uint32_t *value)
{
    *value = 0;
    for (size_t i = 0; i < digits; ++i)
    {
        if (text[i] < '0' || text[i] > '9')
            return false;
        *value = *value * 10u + (uint32_t)(text[i] - '0');
    }
    return true;
}

static bool read_fields(const char *text, char separator, size_t first_digits,
                        uint32_t *first, uint32_t *second, uint32_t *third)
{
    const char *second_text = text + first_digits + 1;
    const char *third_text = second_text + 3;
    return read_number(text, first_digits, first) && text[first_digits] == separator &&
           read_number(second_text, 2, second) && second_text[2] == separator &&
           read_number(third_text, 2, third) && third_text[2] == '\0';
}

bool api_parse_datetime(const command_t *command, clock_datetime_t *datetime)
{
    if (command->argc != 2)
        return false;

    uint32_t year, month, day, hour, minute, second;
    if (!read_fields(command->argv[0], '-', 4, &year, &month, &day) ||
        !read_fields(command->argv[1], ':', 2, &hour, &minute, &second) ||
        month > 12 || day > 31 || hour > 23 || minute > 59 || second > 59)
        return false;

    *datetime = (clock_datetime_t){
        .year = (uint16_t)year,
        .month = (uint8_t)month,
        .day = (uint8_t)day,
        .hour = (uint8_t)hour,
        .minute = (uint8_t)minute,
        .second = (uint8_t)second,
    };
    return true;
}
