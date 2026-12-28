#pragma once

#include "system_info/sort.h"

#include <map>
#include <string>

const std::map<std::string, SortMode> sortModes{
    {"cpu", SortMode::cpu},
    {"mem", SortMode::mem},
    {"pid", SortMode::pid},
    {"name", SortMode::name},
};
