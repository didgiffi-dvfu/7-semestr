#include "file_operations.h"

#include <system_error>

bool replace_file(const std::filesystem::path& source,
                  const std::filesystem::path& destination)
{
    // В POSIX rename заменяет существующий файл назначения.
    std::error_code error;
    std::filesystem::rename(source, destination, error);
    return !error;
}
