set(SOURCES src/user_info.cpp src/process.cpp src/system_info.cpp)
set(HEADERS include/system_info/process_info.h include/system_info/process.h include/system_info/sort.h include/system_info/user_info.h include/system_info/system_info.h)

add_library(system_info ${SOURCES} ${HEADERS})
target_include_directories(system_info PUBLIC include)
