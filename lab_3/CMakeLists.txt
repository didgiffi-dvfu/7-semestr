# Минимальная поддерживаемая версия CMake
cmake_minimum_required(VERSION 3.10)

# Название проекта
project(temperature_monitor LANGUAGES CXX)

# Стандарт языка C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Генерировать compile_commands.json — по нему редактор (VS Code / clangd)
# точно видит все include-пути и перестаёт подсвечивать заголовки красным.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- 1. БИБЛИОТЕКА os_time ---
# Модули: время (time_*) и запись в файл (logger_*).
#   Windows: WinAPI
#   UNIX:    POSIX
# Имя библиотеки одинаковое в обеих ветках (os_time).

if(WIN32)
    add_library(os_time STATIC
        src/windows/time_win.cpp
        src/windows/logger_win.cpp)
    add_library(file_operations STATIC src/windows/file_operations_win.cpp)
else()
    add_library(os_time STATIC
        src/unix/time_unix.cpp
        src/unix/logger_unix.cpp)
    add_library(file_operations STATIC src/unix/file_operations_unix.cpp)
endif()

# Заголовки библиотеки лежат в include/.
target_include_directories(os_time PUBLIC include)
target_include_directories(file_operations PUBLIC include)

# В Windows пока собираем только модуль открытия и закрытия порта.
# Приёмник и симулятор подключим после настройки порта, чтения и записи.
if(WIN32)
    add_library(serial_port STATIC src/windows/serial_port_win.cpp)
    target_include_directories(serial_port PUBLIC include)
endif()

# Сейчас программы с последовательным портом собираем на macOS/Linux.
if(UNIX)
    find_package(Threads REQUIRED)

    add_library(serial_port STATIC src/unix/serial_port_unix.cpp)
    target_include_directories(serial_port PUBLIC include)

    add_executable(receiver
        src/receiver.cpp
        src/temperature.cpp
        src/measurement_log.cpp)
    target_link_libraries(receiver PRIVATE serial_port os_time file_operations)

    add_executable(simulator src/simulator.cpp)
    target_link_libraries(simulator PRIVATE serial_port Threads::Threads)
endif()
