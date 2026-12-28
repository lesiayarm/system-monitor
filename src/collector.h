#pragma once

#include "system_info/process_info.h"
#include "system_info/system_info.h"

#include <functional>
#include <memory>
#include <stop_token>

struct Snapshot {
    std::chrono::steady_clock::time_point time;
    std::vector<CpuInfo> cpu;
    RAMInfo ram{};
    std::vector<DiskInfo> disks;
    std::vector<ProcessInfo> processes;
    std::string error;
};

void Collect(std::stop_token stop, const std::function<void(std::shared_ptr<const Snapshot>)>& publish);
