#include "serial_port.h"
#include "temperature.h"
#include "os_time.h"
#include "file_operations.h"

#include <chrono>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>

// Сообщение должно целиком содержать одно конечное число.
static bool parse_temperature(const std::string& line, double& temperature)
{
    try
    {
        std::size_t consumed = 0;
        double value = std::stod(line, &consumed);

        if (consumed != line.size() || !std::isfinite(value))
        {
            return false;
        }

        temperature = value;
        return true;
    }
    catch (const std::invalid_argument&)
    {
        return false;
    }
    catch (const std::out_of_range&)
    {
        return false;
    }
}

// Закрываем поток перед заменой файла и снова открываем его для дозаписи.
static bool prune_measurements_log(
    std::ofstream& log,
    std::chrono::system_clock::time_point now)
{
    const std::string path = "measurements.log";
    const std::string temporary_path = path + ".tmp";
    const std::time_t cutoff = std::chrono::system_clock::to_time_t(
        now - std::chrono::hours(24));

    log.close();
    if (!log)
    {
        return false;
    }

    std::ifstream input(path);
    std::ofstream output(temporary_path, std::ios::trunc);
    if (!input || !output)
    {
        return false;
    }

    bool removed = false;
    std::string line;
    while (std::getline(input, line))
    {
        std::tm utc{};
        std::istringstream date(line.substr(0, 19));
        date.imbue(std::locale::classic());
        date >> std::get_time(&utc, "%Y-%m-%d %H:%M:%S");

        // При повреждении строки сохраняем исходный файл и сообщаем об ошибке.
        if (date.fail() || line.size() < 26 || line.substr(19, 7) != " UTC | ")
        {
            std::cerr << "Invalid timestamp in measurements.log\n";
            return false;
        }

        // В логе UTC: mktime здесь не подходит, он использует местный пояс.
        std::time_t timestamp;
        if (!utc_to_timestamp(utc, timestamp))
        {
            return false;
        }

        if (timestamp >= cutoff)
        {
            output << line << '\n';
        }
        else
        {
            removed = true;
        }
    }

    if (!input.eof() || input.bad())
    {
        return false;
    }
    input.close();
    output.close();
    if (!output)
    {
        return false;
    }

    if (removed)
    {
        if (!replace_file(temporary_path, path))
        {
            return false;
        }
    }
    else
    {
        std::error_code error;
        std::filesystem::remove(temporary_path, error);
        if (error)
        {
            return false;
        }
    }

    log.open(path, std::ios::app);
    return static_cast<bool>(log);
}

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: receiver PORT\n";
        return 1;
    }

    SerialPort port;
    SerialSettings settings;

    if (!port.open(argv[1], settings))
    {
        std::cerr << "Cannot open port\n";
        return 1;
    }

    // Дозапись сохраняет измерения, оставшиеся после предыдущего запуска.
    std::ofstream measurements_log("measurements.log", std::ios::app);

    if (!measurements_log)
    {
        std::cerr << "Cannot open measurements.log\n";
        return 1;
    }

    // В файле всегда используем точку и сохраняем точность double.
    measurements_log.imbue(std::locale::classic());
    measurements_log << std::setprecision(std::numeric_limits<double>::max_digits10);

    if (!prune_measurements_log(measurements_log, std::chrono::system_clock::now()))
    {
        std::cerr << "Cannot clean measurements.log\n";
        return 1;
    }

    auto next_cleanup = std::chrono::steady_clock::now() + std::chrono::minutes(1);

    std::cout << "Waiting for temperature...\n" << std::flush;

    // Незавершённое сообщение сохраняется между чтениями из порта.
    std::string pending;

    while (true)
    {
        // Проверяем до чтения: очистка работает и при отсутствии новых данных.
        if (std::chrono::steady_clock::now() >= next_cleanup)
        {
            if (!prune_measurements_log(measurements_log, std::chrono::system_clock::now()))
            {
                std::cerr << "Cannot clean measurements.log\n";
                return 1;
            }
            next_cleanup = std::chrono::steady_clock::now() + std::chrono::minutes(1);
        }

        std::string chunk;

        if (!port.read(chunk))
        {
            std::cerr << "Read failed\n";
            return 1;
        }

        if (chunk.empty())
        {
            continue;
        }

        pending += chunk;

        std::size_t newline_pos;

        while ((newline_pos = pending.find('\n')) != std::string::npos)
        {
            std::string line = pending.substr(0, newline_pos);
            pending.erase(0, newline_pos + 1);

            // Поддерживаем окончания строк как \n, так и \r\n.
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }

            double temperature;

            if (!parse_temperature(line, temperature))
            {
                std::cerr << "Invalid temperature: " << line << '\n';
                continue;
            }

            // Отмечаем время приёма полного корректного измерения.
            Measurement measurement{
                std::chrono::system_clock::now(),
                temperature
            };

            // Внутри Measurement сохраняем time_point; дату форматируем
            // для вывода и лога. UTC исключает неоднозначность часового пояса.
            std::time_t timestamp =
                std::chrono::system_clock::to_time_t(measurement.timestamp);
            std::tm utc_time{};
            if (!timestamp_to_utc(timestamp, utc_time))
            {
                std::cerr << "Cannot format measurement time\n";
                continue;
            }

            measurements_log << std::put_time(&utc_time, "%Y-%m-%d %H:%M:%S")
                             << " UTC | " << measurement.temperature << " C\n";
            measurements_log.flush();

            if (!measurements_log)
            {
                std::cerr << "Cannot write to measurements.log\n";
                return 1;
            }

            std::cout << std::put_time(&utc_time, "%Y-%m-%d %H:%M:%S")
                      << " UTC | " << measurement.temperature << " C"
                      << std::endl;
        }
    }
}
