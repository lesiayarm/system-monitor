#pragma once

#include <csignal>
#include <cstdint>
#include <map>
#include <string>

const std::map<std::string, uint32_t> signalTypes{
    {"TERM", SIGTERM},
    {"KILL", SIGKILL},
    {"STOP", SIGSTOP},
    {"CONT", SIGCONT},
};
