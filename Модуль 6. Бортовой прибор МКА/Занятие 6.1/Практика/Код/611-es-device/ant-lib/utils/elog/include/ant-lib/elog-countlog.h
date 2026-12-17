#pragma once

#include <stdint.h>
#include <string.h>

#include "ant-lib/elog-types.h"

class ElogCountlog
{
public:
    ElogCountlog()
    {
        _idx = 0;
        memset(_en, 0, sizeof(_en));
        memset(_cell, 0, sizeof(_cell));

        for (int i = 0; i < ELOG_LEVELS_COUNT; i++)
        {
            // by default all levels are enabled
            _en[i] = true;
        }
    };

    bool     set_level(elog_levels_t countlog_level);
    uint16_t get_counters(elog_levels_t level, elog_head_t* buffer, uint16_t number_of_cells);

    uint32_t get_number_of_errors();
    uint32_t get_number_of_warnings();
    uint32_t get_number_of(elog_levels_t level);

    uint32_t delete_cells(elog_levels_t level);
    uint32_t delete_all_cells();

    uint16_t countlog(const char* module, int16_t code, elog_levels_t level);

private:
    // current idx of first free cell
    uint16_t _idx = 0;

    // array of cells to store reports
    elog_head_t _cell[ELOG_REPORT_CELLS_COUNT] = {};

    void _delete_cell(uint16_t idx);

    // array of enable flags for every level
    bool _en[ELOG_LEVELS_COUNT] = {0};
};
