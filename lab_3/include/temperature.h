#ifndef TEMPERATURE_H
#define TEMPERATURE_H


#include <chrono>
#include <cstddef>
#include <stdexcept>

struct Measurement
{
    std::chrono::system_clock::time_point timestamp;
    double temperature;
};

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
