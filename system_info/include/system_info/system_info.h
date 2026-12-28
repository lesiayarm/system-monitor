#pragma once

#include <cstddef>
#include <cstdint>
#include <mach/mach_init.h>
#include <mach/message.h>
#include <mach/vm_map.h>
#include <mach/vm_types.h>
#include <string>
#include <vector>

#include <mach/mach.h>
#include <mach/mach_host.h>

struct RAMInfo {
    int64_t total;
    int64_t used;
    int64_t free;
    int64_t swap;
};

struct DiskInfo {
    uint64_t total;
    uint64_t free;
    std::string path;
    std::string name;
};

struct CpuInfo {
    uint64_t busy;
    uint64_t total;
    double usage;
};

struct CpuInfoDeleter {
    mach_msg_type_number_t count;

    void operator()(integer_t* ptr) const noexcept {
        vm_deallocate(
            mach_task_self(),
            reinterpret_cast<vm_address_t>(ptr),
            count * sizeof(integer_t));
    }
};

RAMInfo GetRamInfo();

std::vector<DiskInfo> GetDiskInfo();

std::vector<CpuInfo> GetCpuInfo();
