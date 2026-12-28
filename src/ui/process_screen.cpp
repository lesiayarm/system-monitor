#include "sort.h"
#include "system_info/process.h"
#include "system_info/user_info.h"
#include "ui.h"

#include <algorithm>
#include <format>
#include <sys/proc.h>

namespace {

std::string Status(uint32_t status) {
    switch (status) {
    case SIDL:
        return "Idle";
    case SRUN:
        return "Run";
    case SSLEEP:
        return "Sleep";
    case SSTOP:
        return "Stop";
    case SZOMB:
        return "Zombie";
    default:
        return "?";
    }
}

std::string Username(uid_t uid) {
    auto name = GetUsername(uid);
    return name.empty() ? std::to_string(uid) : name;
}

ftxui::Element Row(const ProcessInfo* process, int width) {
    auto field = [](std::string value, int columns) {
        return ftxui::text(std::move(value)) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, columns);
    };
    ftxui::Elements cells;
    cells.push_back(field(process ? std::to_string(process->pid) : "PID", 7));
    cells.push_back(field(process ? std::to_string(process->ppid) : "PPID", 7));
    cells.push_back(ftxui::text(process ? process->name : "NAME") | ftxui::flex);
    cells.push_back(ftxui::text(" "));
    cells.push_back(field(process ? Username(process->uid) : "USER", width >= 90 ? 16 : 10));
    cells.push_back(field(process ? Status(process->status) : "STATE", 7));
    cells.push_back(field(process ? std::format("{:7.1f}", process->cpu_usage) : "   CPU%", 8) | ftxui::color(ftxui::Color::Cyan));
    cells.push_back(field(process ? std::format("{:8.1f}", process->mem_size / 1048576.0) : " MEM MiB", 9));
    if (!process) {
        cells.push_back(ftxui::text("   UPTIME"));
    } else {
        const auto uptimeSeconds = std::chrono::duration_cast<std::chrono::seconds>(process->up_time).count();
        cells.push_back(ftxui::text(std::format(" {:02}:{:02}:{:02}", uptimeSeconds / 3600, uptimeSeconds / 60 % 60, uptimeSeconds % 60)));
    }
    return ftxui::hbox(std::move(cells));
}
} // namespace

ftxui::Element RenderProcessScreen(const Snapshot& snapshot, const ProcessView& view, int& offset, int rows, int width) {
    auto processes = snapshot.processes;
    std::erase_if(processes, [&](const ProcessInfo& process) {
        return !process.name.contains(view.filter) || (!view.user.empty() && Username(process.uid) != view.user);
    });
    SortProcesses(processes, sortModes.at(view.sort));
    if (view.reverse) {
        std::ranges::reverse(processes);
    }

    int processCount = processes.size();
    int visibleRows = std::max(0, rows - 2);
    offset = std::clamp(offset, 0, std::max(0, processCount - visibleRows));
    auto viewSummary = std::format("{} processes   sort {} {}", processCount, view.sort, view.reverse ? "↓" : "↑");
    if (!view.filter.empty())
        viewSummary += "   filter " + view.filter;
    if (!view.user.empty())
        viewSummary += "   user " + view.user;

    ftxui::Elements lines{ftxui::text(viewSummary) | ftxui::dim, Row(nullptr, width) | ftxui::bold | ftxui::inverted};
    for (int i = offset; i < std::min(processCount, offset + visibleRows); ++i) {
        lines.push_back(Row(&processes[i], width));
    }
    if (!processCount) {
        lines.push_back(ftxui::text("No matching processes") | ftxui::dim);
    }
    return ftxui::vbox(std::move(lines));
}
