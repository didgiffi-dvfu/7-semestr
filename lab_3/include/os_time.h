#ifndef OS_TIME_H
#define OS_TIME_H

#include <string>
#include <cstdio>
#include <ctime>

struct TimePoint
{
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
    int millis;
};

TimePoint date_time_now();

unsigned long current_pid();

// Общий интерфейс преобразований UTC, реализация зависит от ОС.
bool utc_to_timestamp(std::tm utc, std::time_t& timestamp);
bool timestamp_to_utc(std::time_t timestamp, std::tm& utc);

inline std::string date_time_formatter(const TimePoint &t)
{
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d.%03d", t.year, t.month, t.day, t.hour, t.minute, t.second, t.millis);
    return std::string(buf);
}
#endif
