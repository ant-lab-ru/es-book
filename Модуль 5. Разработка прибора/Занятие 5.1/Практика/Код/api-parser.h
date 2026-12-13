#pragma once

#include "clock/clock.h"
#include "stdio-text-protocol/stdio-text-protocol.h"

bool api_parse_datetime(const command_t *command, clock_datetime_t *datetime);
