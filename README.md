# System Monitor for macOS

An interactive terminal monitor written in C++23. Watch CPU, memory and disk usage, then switch to a live process list without leaving the terminal. The monitor keeps collecting data while you scroll or type a command.

![System Monitor showing live resource usage, then sorting and filtering running processes](assets/demo.gif)

## Build and run

You need macOS, a C++23 compiler and standard library with support for `std::jthread` and `std::format`, Git, CMake 3.22+ and Conan 2. Run the monitor in an interactive terminal.

```sh
git clone https://github.com/lesiayarm/system-monitor.git
cd system-monitor
./scripts/build.sh
./build/proj_cpp
```

The [build script](scripts/build.sh) detects a default Conan profile if needed, exports the recipes from the libraries' tagged GitHub releases, and uses Conan to install both libraries and FTXUI. For a release build, run `BUILD_TYPE=Release ./scripts/build.sh`.

| Conan requirement | Repository |
| --- | --- |
| `thread_pool/0.1.0@lesiayarm/stable` | [thread_pool](https://github.com/lesiayarm/thread_pool) |
| `system_info/0.1.0@lesiayarm/stable` | [system_info](https://github.com/lesiayarm/system_info) |

If the package recipes are already in your Conan cache or in a configured remote, run `CONAN_BOOTSTRAP=0 ./scripts/build.sh` to skip fetching the recipes from GitHub.

## Try it

The monitor opens on the **System** screen with total and per-core CPU usage, RAM, swap and disk space.

1. Press `2` to see running processes.
2. Type `:sort cpu` and press Enter. Press `r` to put the busiest processes first.
3. Enter `:filter python` to narrow the list to process names containing `python`. Matching is case-sensitive.
4. Enter `:reset` to clear the filters and return to ascending PID order.

Filters and sorting persist across refreshes. Press `1` to return to the system overview.

### Keyboard shortcuts

| Key | Action |
| --- | --- |
| `1` / `2` | Switch between System and Processes |
| ↑ / ↓ | Scroll the current screen by one row |
| `r` | Reverse the process sort order |
| `:` | Start typing a command |
| Enter / Esc | Run or cancel the command |
| `q` / Ctrl+C | Quit (`q` works outside command mode) |

### Commands

| Command | Effect |
| --- | --- |
| `:sort <key>` | Sort by `cpu`, `mem`, `pid` or `name` |
| `:filter <text>` | Match a substring of the process name |
| `:user <name>` | Show processes owned by the specified user |
| `:signal <pid> <signal>` | Send `TERM`, `KILL`, `STOP` or `CONT` to a process |
| `:reset` | Clear both filters and restore the default sort order |

Signals affect real processes. Check the PID before sending a signal. The monitor rejects its own PID and reports permission errors.

## How it works

The [collector](src/collector.cpp) targets one snapshot per second. It submits one task per PID to the fixed-size thread pool and reads system metrics while the workers inspect processes through `libproc`. It collects the results through futures and skips processes that could not be read.

The [FTXUI interface](src/ui/ui.cpp) and collector share a pointer to the latest completed snapshot. The UI holds a mutex only long enough to copy that pointer, then sorts, filters and renders outside the lock. The collector can publish the next snapshot while the UI is still drawing the previous one.

### Reading CPU percentages

System CPU usage comes from changes in Mach CPU tick counters. For each process, the monitor divides the CPU time accumulated between samples by the elapsed wall time. **100% represents one fully occupied core**, so a multithreaded process can exceed 100%.

A newly observed process shows 0% until the next sample. The collector checks both PID and start time to avoid attributing CPU time to a different process that reused the same PID.

## Publish to a Conan registry

Create a Conan 2 repository with write access, for example in Cloudsmith. Build each package from its tagged checkout using the instructions in the library's README. For the monitor's default Debug build, pass `-s build_type=Debug` to `conan create` for `system_info`. Add the registry URL and sign in with its API key. [Cloudsmith Conan setup](https://docs.cloudsmith.com/formats/conan-repository)

```sh
conan remote add monitor-packages https://conan.cloudsmith.io/OWNER/REPOSITORY/
conan remote login monitor-packages USERNAME
conan upload 'thread_pool/0.1.0@lesiayarm/stable' -r monitor-packages --confirm
conan upload 'system_info/0.1.0@lesiayarm/stable' -r monitor-packages --confirm
conan list '*@lesiayarm/stable:*' -r monitor-packages
```

Keep Conan Center enabled to resolve FTXUI and run `CONAN_BOOTSTRAP=0 ./scripts/build.sh` to use the configured remotes. Publishing to Conan Center itself requires a pull request to Conan Center Index. [Conan Center contribution guide](https://docs.conan.io/2/tutorial/conan_repositories/conan_center.html)
