#include "ui.h"
#include "signal_type.h"
#include "sort.h"

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/screen/terminal.hpp>

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cstring>
#include <memory>
#include <mutex>
#include <sstream>
#include <thread>
#include <unistd.h>

namespace {

struct State {
    ScreenType page = ScreenType::System;
    ProcessView view;
    int systemOffset = 0;
    int processOffset = 0;
    bool typing = false;
    std::string command;
    std::string message;
};

std::string SendSignal(std::istringstream& args) {
    std::string pidText, signalName, extra;
    if (!(args >> pidText >> signalName) || args >> extra || !signalTypes.contains(signalName)) {
        return "Usage: signal <pid> TERM|KILL|STOP|CONT";
    }
    pid_t pid{};
    auto pidEnd = pidText.data() + pidText.size();
    auto parseResult = std::from_chars(pidText.data(), pidEnd, pid);
    if (parseResult.ec != std::errc{} || parseResult.ptr != pidEnd || pid <= 0 || pid == getpid()) {
        return "Enter a positive PID other than this monitor";
    }
    if (kill(pid, signalTypes.at(signalName)) != 0) {
        return std::strerror(errno);
    }
    return "Sent " + signalName + " to PID " + pidText;
}

std::string Execute(State& state) {
    std::istringstream input(state.command);
    std::string cmd, value, extra;
    input >> cmd;
    if (cmd == "signal") {
        return SendSignal(input);
    }
    auto& view = state.view;
    if (cmd == "reset" && !(input >> extra)) {
        view = {};
    } else if (cmd == "sort" && input >> value && !(input >> extra) && sortModes.contains(value)) {
        view.sort = value;
    } else if (cmd == "filter" && std::getline(input >> std::ws, value)) {
        view.filter = value;
    } else if (cmd == "user" && input >> value && !(input >> extra)) {
        view.user = value;
    } else {
        return "Commands: sort cpu|mem|pid|name, filter <text>, user <name>, signal, reset";
    }
    state.processOffset = 0;
    state.page = ScreenType::Processes;
    return {};
}

void EditCommand(State& state, const ftxui::Event& event) {
    if (event == ftxui::Event::Return || event == ftxui::Event::Escape) {
        if (event == ftxui::Event::Return) {
            state.message = Execute(state);
        }
        state.typing = false;
        state.command.clear();
    } else if (event == ftxui::Event::Backspace && !state.command.empty()) {
        auto pos = state.command.size() - 1;
        while (pos && (state.command[pos] & 0xC0) == 0x80) {
            --pos;
        }
        state.command.erase(pos);
    } else if (event.is_character()) {
        state.command += event.character();
    }
}

ftxui::Element Footer(const State& state) {
    if (state.typing) {
        return ftxui::hbox({ftxui::text(":") | ftxui::color(ftxui::Color::Cyan), ftxui::text(state.command), ftxui::text(" ") | ftxui::inverted | ftxui::focus}) | ftxui::xframe;
    }
    if (!state.message.empty()) {
        return ftxui::text(state.message) | ftxui::color(ftxui::Color::Yellow);
    }
    return ftxui::text(" 1 System   2 Processes   ↑↓ Scroll   r Reverse   : Command   q Quit");
}

ftxui::Element Draw(const State& state, ftxui::Element content) {
    auto title = state.page == ScreenType::System ? "SYSTEM" : "PROCESSES";
    return ftxui::vbox({ftxui::hbox({ftxui::text(" SYSTEM MONITOR ") | ftxui::bold | ftxui::color(ftxui::Color::Cyan), ftxui::filler(), ftxui::text(title) | ftxui::bold, ftxui::text(" ")}),
                        ftxui::separator(),
                        std::move(content) | ftxui::yframe | ftxui::flex,
                        ftxui::separator(),
                        Footer(state)}) |
           ftxui::border;
}
} // namespace

int RunUI() {
    State state;
    auto screen = ftxui::ScreenInteractive::Fullscreen();
    std::mutex snapshotMutex;
    std::shared_ptr<const Snapshot> latestSnapshot;
    int exitCode = 0;

    auto renderer = ftxui::Renderer([&] {
        std::shared_ptr<const Snapshot> snapshot;
        {
            std::lock_guard lock(snapshotMutex);
            snapshot = latestSnapshot;
        }
        if (!snapshot) {
            return Draw(state, ftxui::text("Collecting system data…") | ftxui::center);
        }
        if (!snapshot->error.empty()) {
            return Draw(state, ftxui::text(snapshot->error) | ftxui::color(ftxui::Color::Red));
        }
        auto terminal = ftxui::Terminal::Size();
        int rows = std::max(1, terminal.dimy - 6);
        int width = terminal.dimx - 2;
        if (state.page == ScreenType::System) {
            return Draw(state, RenderSystemScreen(*snapshot, state.systemOffset, rows, width));
        }
        return Draw(state, RenderProcessScreen(*snapshot, state.view, state.processOffset, rows, width));
    });

    auto component = ftxui::CatchEvent(renderer, [&](ftxui::Event event) {
        if (event == ftxui::Event::Custom) {
            return true;
        }
        if (event == ftxui::Event::CtrlC || (!state.typing && event == ftxui::Event::Character('q'))) {
            exitCode = event == ftxui::Event::CtrlC ? 130 : 0;
            screen.Exit();
            return true;
        }
        if (state.typing) {
            EditCommand(state, event);
            return true;
        }
        auto& offset = state.page == ScreenType::System ? state.systemOffset : state.processOffset;
        if (event == ftxui::Event::Character('1')) {
            state.page = ScreenType::System;
        } else if (event == ftxui::Event::Character('2')) {
            state.page = ScreenType::Processes;
        } else if (event == ftxui::Event::Character(':')) {
            state.typing = true;
        } else if (event == ftxui::Event::Character('r')) {
            state.view.reverse = !state.view.reverse;
            state.processOffset = 0;
        } else if (event == ftxui::Event::ArrowDown) {
            ++offset;
        } else if (event == ftxui::Event::ArrowUp) {
            offset = std::max(0, offset - 1);
        } else {
            return false;
        }
        state.message.clear();
        return true;
    });

    std::jthread collector([&](std::stop_token stop) {
        Collect(stop, [&](std::shared_ptr<const Snapshot> snapshot) {
            {
                std::lock_guard lock(snapshotMutex);
                latestSnapshot = std::move(snapshot);
            }
            screen.PostEvent(ftxui::Event::Custom);
        });
    });
    screen.Loop(component);
    collector.request_stop();
    collector.join();
    return latestSnapshot && !latestSnapshot->error.empty() ? 1 : exitCode;
}
