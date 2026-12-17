#include "ant-lib/elog-countlog.h"

#include <string.h>

bool ElogCountlog::set_level(elog_levels_t countlog_level)
{
    for (int i = 0; i < ELOG_LEVELS_COUNT; i++)
    {
        _en[i] = i <= countlog_level ? true : false;
    }

    return true;
}

uint16_t ElogCountlog::get_counters(elog_levels_t level, elog_head_t* buffer, uint16_t number_of_cells)
{
    if (level >= ELOG_LEVELS_COUNT || !buffer)
    {
        return UINT16_MAX;
    }

    if (_idx > ELOG_REPORT_CELLS_COUNT)
    {
        _idx = ELOG_REPORT_CELLS_COUNT;
    }

    uint16_t out_idx = 0;
    for (int i = 0; i < _idx; i++)
    {
        if (_cell[i].level != level)
        {
            continue;
        }

        if (out_idx >= number_of_cells)
        {
            return number_of_cells;
        }

        buffer[out_idx++] = _cell[i];
    }

    return out_idx;
}

uint32_t ElogCountlog::get_number_of(elog_levels_t level)
{
    if (level >= ELOG_LEVELS_COUNT)
    {
        return UINT32_MAX;
    }

    if (_idx > ELOG_REPORT_CELLS_COUNT)
    {
        _idx = ELOG_REPORT_CELLS_COUNT;
    }

    uint32_t counter = 0;

    for (int i = 0; i < _idx; i++)
    {
        if (_cell[i].level != level)
        {
            continue;
        }

        counter += _cell[i].count;
    }

    return counter;
}

uint32_t ElogCountlog::get_number_of_errors()
{
    return get_number_of(ELOG_ERROR_LEVEL);
}

uint32_t ElogCountlog::get_number_of_warnings()
{
    return get_number_of(ELOG_WARN_LEVEL);
}

uint16_t ElogCountlog::countlog(const char* module, int16_t code, elog_levels_t level)
{
    if (level >= ELOG_LEVELS_COUNT || !module)
    {
        return ELOG_COUNT_MAX_VALUE; // Invalid level
    }

    if (!_en[level])
    {
        return ELOG_COUNT_MAX_VALUE; // Count log for this level off
    }

    if (_idx > ELOG_REPORT_CELLS_COUNT)
    {
        _idx = ELOG_REPORT_CELLS_COUNT;
    }

    for (int i = 0; i < _idx; i++)
    {
        if (_cell[i].module != *(uint32_t*)module)
        {
            continue;
        }

        if (_cell[i].code != code)
        {
            continue;
        }

        if (_cell[i].level != level)
        {
            continue;
        }

        if (_cell[i].count < ELOG_COUNT_MAX_VALUE)
        {
            _cell[i].count++;
        }

        return _cell[i].count;
    }

    // Adding new code to cells

    if (_idx >= ELOG_REPORT_CELLS_COUNT)
    {
        return ELOG_COUNT_MAX_VALUE; // Cells overflow
    }

    _cell[_idx].module = *(uint32_t*)module;
    _cell[_idx].code   = code;
    _cell[_idx].level  = level;
    _cell[_idx].count  = 1;

    _idx++;

    // for new error count = 1
    return 1;
}

void ElogCountlog::_delete_cell(uint16_t idx)
{
    if (idx >= ELOG_REPORT_CELLS_COUNT)
    {
        return;
    }

    if (idx >= _idx)
    {
        return;
    }

    for (int i = idx; i < _idx - 1; i++)
    {
        memcpy(&_cell[i], &_cell[i + 1], sizeof(elog_head_t));
    }

    memset(&_cell[_idx - 1], 0, sizeof(elog_head_t));

    _idx--;
}

uint32_t ElogCountlog::delete_cells(elog_levels_t level)
{
    if (level >= ELOG_LEVELS_COUNT)
    {
        return 0;
    }

    if (_idx > ELOG_REPORT_CELLS_COUNT)
    {
        _idx = ELOG_REPORT_CELLS_COUNT;
    }

    uint32_t counter = 0;

    for (int i = _idx - 1; i >= 0; i--)
    {
        if (_cell[i].level != level)
        {
            continue;
        }

        // this action can move all cells at one position
        _delete_cell(i);
        counter++;
    }

    return counter;
}

uint32_t ElogCountlog::delete_all_cells()
{
    uint32_t counter = 0;

    for (int i = 0; i < ELOG_REPORT_CELLS_COUNT; i++)
    {
        if (_cell[i].count > 0 && _cell[i].module > 0)
        {
            counter++;
        }
    }

    _idx = 0;
    memset(_cell, 0, sizeof(_cell));

    return counter;
}
