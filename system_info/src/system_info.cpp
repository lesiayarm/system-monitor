#include "system_info/system_info.h"

#include <cstddef>
#include <cstdint>
#include <mach/kern_return.h>
#include <mach/mach_host.h>
#include <mach/mach_init.h>
#include <mach/processor_info.h>
#include <sys/sysctl.h>

#include <memory>
#include <sys/mount.h>
#include <unistd.h>
#include <vector>

RAMInfo GetRamInfo() {
    RAMInfo result = {};

    size_t memSizeLen = sizeof(result.total);
    sysctlbyname("hw.memsize", &result.total, &memSizeLen, NULL, 0);

    vm_statistics64_data_t vmStats{};
    mach_msg_type_number_t vmStatsCount = HOST_VM_INFO64_COUNT;

    auto hostPort = mach_host_self();
    auto vmStatsStatus = host_statistics64(hostPort, HOST_VM_INFO64, reinterpret_cast<host_info64_t>(&vmStats), &vmStatsCount);
    mach_port_deallocate(mach_task_self(), hostPort);
    if (vmStatsStatus != KERN_SUCCESS) {
        return {};
    }

    result.free = static_cast<int64_t>(vmStats.free_count) * getpagesize();
    result.used = result.total - result.free;

    xsw_usage swap{};
    size_t swapLen = sizeof(swap);

    sysctlbyname("vm.swapusage", &swap, &swapLen, NULL, 0);

    result.swap = swap.xsu_used;

    return result;
}

std::vector<DiskInfo> GetDiskInfo() {
    struct statfs* mounts = nullptr;
    int mountCount = getmntinfo(&mounts, MNT_NOWAIT);

    std::vector<DiskInfo> result;
    result.reserve(mountCount);

    for (int i = 0; i < mountCount; ++i) {
        const auto& fs = mounts[i];

        DiskInfo diskInfo{};

        diskInfo.path = fs.f_mntonname;
        diskInfo.name = fs.f_mntfromname;
        diskInfo.total = fs.f_blocks * fs.f_bsize;
        diskInfo.free = fs.f_bfree * fs.f_bsize;

        result.push_back(diskInfo);
    }

    return result;
}

std::vector<CpuInfo> GetCpuInfo() {
    natural_t cpuCount{};
    processor_info_array_t rawCpuInfo = nullptr;
    mach_msg_type_number_t cpuInfoCount{};

    auto hostPort = mach_host_self();
    auto cpuInfoStatus = host_processor_info(hostPort, PROCESSOR_CPU_LOAD_INFO, &cpuCount, &rawCpuInfo, &cpuInfoCount);
    mach_port_deallocate(mach_task_self(), hostPort);
    if (cpuInfoStatus != KERN_SUCCESS) {
        return {};
    }

    std::unique_ptr<integer_t[], CpuInfoDeleter> cpuInfoBuffer(rawCpuInfo, CpuInfoDeleter{cpuInfoCount});
    auto cpuLoad = reinterpret_cast<processor_cpu_load_info_t>(cpuInfoBuffer.get());

    std::vector<CpuInfo> result;
    result.reserve(cpuCount + 1);

    uint64_t totalBusy = 0;
    uint64_t totalTicks = 0;

    result.push_back({});
    for (natural_t i = 0; i < cpuCount; ++i) {
        CpuInfo coreInfo{};

        uint64_t userTicks = cpuLoad[i].cpu_ticks[CPU_STATE_USER];

        auto systemTicks = cpuLoad[i].cpu_ticks[CPU_STATE_SYSTEM];

        auto idleTicks = cpuLoad[i].cpu_ticks[CPU_STATE_IDLE];

        auto niceTicks = cpuLoad[i].cpu_ticks[CPU_STATE_NICE];

        coreInfo.busy = userTicks + systemTicks + niceTicks;
        coreInfo.total = coreInfo.busy + idleTicks;

        totalBusy += coreInfo.busy;
        totalTicks += coreInfo.total;

        result.push_back(coreInfo);
    }

    result[0].busy = totalBusy;
    result[0].total = totalTicks;

    return result;
}