#include "file_operations.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

bool replace_file(const std::filesystem::path& source,
                  const std::filesystem::path& destination)
{
    // В Windows обычный rename не заменяет существующий файл.
    // Широкая версия API поддерживает пути с кириллицей.
    return ::MoveFileExW(source.c_str(), destination.c_str(),
                         MOVEFILE_REPLACE_EXISTING) != 0;
}
