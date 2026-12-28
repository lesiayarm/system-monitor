#pragma once

#include <chrono>
#include <string>

struct ProcessInfo {
    uint32_t pid;      // pbi_pid
    uint32_t ppid;     // pbi_ppid
    std::string name;  // pbi_name
    uid_t uid;         // pbi_uid // getpwuid in #include <pwd.h>
    uint32_t status;   // <sys/proc.h> /* Status values. */ pbi_status
    uint64_t mem_size; // pti_resident_size
    uint64_t cpu_ns{};
    double cpu_usage;                                 // proc_threadinfo * pth_cpu_usage to %
    std::chrono::system_clock::time_point start_time; // pbi_start_tvusec +! pbi_start_tvsec
    std::chrono::microseconds up_time;                // - start_time
};
