#ifndef TEMPERATURE_H
#define TEMPERATURE_H


#include <chrono>
#include <cstddef>   // std::size_t — целочисленный тип для количества измерений.
#include <ratio>     // std::ratio<86400> — задаёт длительность одной единицы Day в секундах.
#include <stdexcept> // std::logic_error — исключение при попытке считать среднее без измерений.
#include <string>    // std::string — строка с температурой, полученная из порта.

struct Measurement
{
    std::chrono::system_clock::time_point timestamp;
    double temperature;
};

// Проверить строку и получить из неё температуру.
bool parse_temperature(const std::string& line, double& temperature);

// 2026-11-29 14:37:12 -> 2026-11-29 14:00:00.
inline std::chrono::system_clock::time_point start_of_hour(

    std::chrono::system_clock::time_point timestamp)
{
    return std::chrono::floor<std::chrono::hours>(timestamp);
}

inline std::chrono::system_clock::time_point start_of_day(
    std::chrono::system_clock::time_point timestamp)
{
    using Day = std::chrono::duration<long long, std::ratio<86400>>;
    return std::chrono::floor<Day>(timestamp);
}

// Собирает измерения одного периода (например, часа или суток).
// За границами периода следит receiver, а здесь только арифметика.
struct TemperatureAverage
{
    long double sum = 0.0L;
    std::size_t count = 0;

    void add(double temperature)
    {
        sum += temperature;
        ++count;
    }

    double value() const
    {
        // Если данных нет, среднего тоже нет: это не температура 0 градусов.
        if (count == 0)
        {
            throw std::logic_error("Cannot average an empty period");
        }
        return static_cast<double>(sum / count);
    }

    void reset()
    {
        sum = 0.0L;
        count = 0;
    }
};


#endif
