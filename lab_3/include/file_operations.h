#ifndef FILE_OPERATIONS_H
#define FILE_OPERATIONS_H

#include <filesystem>

// Заменяет destination готовым файлом source из того же каталога.
// При ошибке возвращает false, не удаляя destination заранее.
bool replace_file(const std::filesystem::path& source,
                  const std::filesystem::path& destination);

#endif
