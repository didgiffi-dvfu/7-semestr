#include "serial_port.h"
#include "temperature.h"

#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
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

    std::cout << "Waiting for temperature...\n" << std::flush;

    // Незавершённое сообщение сохраняется между чтениями из порта.
    std::string pending;

    while (true)
    {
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
            const std::tm* utc_time = std::gmtime(&timestamp);

            if (utc_time == nullptr)
            {
                std::cerr << "Cannot format measurement time\n";
                continue;
            }

            measurements_log << std::put_time(utc_time, "%Y-%m-%d %H:%M:%S")
                             << " UTC | " << measurement.temperature << " C\n";
            measurements_log.flush();

            if (!measurements_log)
            {
                std::cerr << "Cannot write to measurements.log\n";
                return 1;
            }

            std::cout << std::put_time(utc_time, "%Y-%m-%d %H:%M:%S")
                      << " UTC | " << measurement.temperature << " C"
                      << std::endl;
        }
    }
}
