#include "system_info/process.h"
#include "system_info/process_info.h"
#include "system_info/user_info.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <libproc.h>
#include <mach/mach_time.h>
#include <memory>
#include <optional>
#include <pwd.h>
#include <sys/proc.h>
#include <sys/proc_info.h>
#include <sys/types.h>

std::optional<ProcessInfo> GetPInfo(uint32_t pid) {
    ProcessInfo pinfo;
    proc_taskallinfo taskInfo = {};
    int bytesRead = proc_pidinfo(pid, PROC_PIDTASKALLINFO, 0, &(taskInfo), sizeof(proc_taskallinfo));

    if (bytesRead != sizeof(proc_taskallinfo)) {
        return std::nullopt;
    }

    pinfo.pid = taskInfo.pbsd.pbi_pid;
    pinfo.ppid = taskInfo.pbsd.pbi_ppid;
    pinfo.name = taskInfo.pbsd.pbi_name;
    pinfo.uid = taskInfo.pbsd.pbi_uid;
    pinfo.status = taskInfo.pbsd.pbi_status;
    pinfo.mem_size = taskInfo.ptinfo.pti_resident_size;
    pinfo.start_time = std::chrono::system_clock::time_point{std::chrono::duration_cast<std::chrono::system_clock::duration>(
        std::chrono::seconds{taskInfo.pbsd.pbi_start_tvsec} + std::chrono::microseconds{taskInfo.pbsd.pbi_start_tvusec})};
    pinfo.up_time = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now() - pinfo.start_time);

    mach_timebase_info_data_t timebase{};
    mach_timebase_info(&timebase);
    pinfo.cpu_ns = (taskInfo.ptinfo.pti_total_user + taskInfo.ptinfo.pti_total_system) * timebase.numer / timebase.denom;
    const auto uptimeNs = std::chrono::duration_cast<std::chrono::nanoseconds>(pinfo.up_time).count();
    pinfo.cpu_usage = uptimeNs > 0 ? 100.0 * pinfo.cpu_ns / uptimeNs : 0;

    return pinfo;
}

std::vector<proc_fdinfo> GetAllFds(uint32_t pid) {
    int data_size = proc_pidinfo(pid, PROC_PIDLISTFDS, 0, NULL, 0);

    auto result = std::vector<proc_fdinfo>(data_size / sizeof(proc_fdinfo));
    int num_of_fds = proc_pidinfo(pid, PROC_PIDLISTFDS, 0, result.data(), data_size) / sizeof(proc_fdinfo);
    result.resize(num_of_fds);

    return result;
}

std::vector<uint32_t> GetAllPids() {
    int data_size = proc_listpids(PROC_ALL_PIDS, 0, NULL, 0);
    if (data_size <= 0) {
        return {};
    }
    std::vector<uint32_t> pids(data_size / sizeof(uint32_t) + 64);
    data_size = proc_listpids(PROC_ALL_PIDS, 0, pids.data(), pids.size() * sizeof(uint32_t));
    pids.resize(std::max(data_size, 0) / sizeof(uint32_t));
    return pids;
}

std::vector<ProcessInfo> GetAllPInfo() {
    auto pids = GetAllPids();
    int num_of_pids = pids.size();
    std::vector<ProcessInfo> processes;
    processes.reserve(num_of_pids);
    for (int i = 0; i < num_of_pids; ++i) {
        auto process = GetPInfo(pids[i]);
        if (process) {
            processes.push_back(process.value());
        }
    }
    return processes;
}

struct Comp {
    bool operator()(const ProcessInfo& left, const ProcessInfo& right) {
        switch (sortMode) {
        case SortMode::cpu:
            return left.cpu_usage < right.cpu_usage;
        case SortMode::mem:
            return left.mem_size < right.mem_size;
        case SortMode::name:
            return left.name < right.name;
        case SortMode::pid:
            return left.pid < right.pid;
        default:
            return true;
        }
    }

    SortMode sortMode;
};

void SortProcesses(std::vector<ProcessInfo>& pInfo, SortMode sortMode) {
    std::sort(pInfo.begin(), pInfo.end(), Comp(sortMode));
}

std::vector<ProcessInfo> GetUserProcesses(const std::vector<ProcessInfo>& data, std::string name) {
    std::vector<ProcessInfo> result;
    auto uid = GetUid(name);
    std::ranges::copy_if(data, std::back_inserter(result), [uid](ProcessInfo info) { return info.uid == uid; });
    return result;
}

std::vector<ProcessInfo> FilterByNameSubstring(const std::vector<ProcessInfo>& data, std::string str) {
    std::vector<ProcessInfo> result;
    std::ranges::copy_if(data, std::back_inserter(result), [&str](ProcessInfo info) { return info.name.contains(str); });
    return result;
}
