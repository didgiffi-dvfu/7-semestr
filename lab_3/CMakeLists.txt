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
else()
    add_library(os_time STATIC
        src/unix/time_unix.cpp
        src/unix/logger_unix.cpp)
endif()

# Заголовки библиотеки лежат в include/.
target_include_directories(os_time PUBLIC include)
