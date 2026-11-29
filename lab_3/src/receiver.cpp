#include "serial_port.h"
#include "temperature.h"
#include "measurement_log.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        cerr << "Usage: receiver PORT\n";
        return 1;
    }

    SerialPort port;
    SerialSettings settings;

    if (!port.open(argv[1], settings))
    {
        cerr << "Cannot open port\n";
        return 1;
    }

    ofstream measurements_log;
    if (!open_measurements_log(measurements_log))
    {
        cerr << "Cannot open measurements.log\n";
        return 1;
    }

    ofstream hourly_log;
    if (!open_hourly_log(hourly_log))
    {
        cerr << "Cannot open hourly.log\n";
        return 1;
    }

    ofstream daily_log;
    if (!open_daily_log(daily_log))
    {
        cerr << "Cannot open daily.log\n";
        return 1;
    }

    if (!prune_measurements_log(measurements_log, chrono::system_clock::now()))
    {
        cerr << "Cannot clean measurements.log\n";
        return 1;
    }

    if (!prune_hourly_log(hourly_log, chrono::system_clock::now()))
    {
        cerr << "Cannot clean hourly.log\n";
        return 1;
    }

    if (!prune_daily_log(daily_log, chrono::system_clock::now()))
    {
        cerr << "Cannot clean daily.log\n";
        return 1;
    }

    auto next_cleanup = chrono::steady_clock::now() + chrono::minutes(1);

    auto started_at = chrono::system_clock::now();
    TemperatureAverage hourly_average;
    auto current_hour = start_of_hour(started_at);

    // Отдельный счётчик: смена часа не сбрасывает среднее за сутки.
    TemperatureAverage daily_average;
    auto current_day = start_of_day(started_at);

    cout << "Waiting for temperature...\n" << flush;

    string pending;

    while (true)
    {
        string chunk;
        if (!port.read(chunk))
        {
            cerr << "Read failed\n";
            return 1;
        }

        auto received_at = chrono::system_clock::now();
        auto new_hour = start_of_hour(received_at);

        if (new_hour > current_hour)
        {
            if (hourly_average.count > 0)
            {
                if (!write_hourly_average(
                        hourly_log, current_hour, hourly_average.value()))
                {
                    cerr << "Cannot output hourly average\n";
                    return 1;
                }
            }

            hourly_average.reset();
            current_hour = new_hour;
        }

        auto new_day = start_of_day(received_at);
        if (new_day > current_day)
        {
            if (daily_average.count > 0)
            {
                if (!write_daily_average(
                        daily_log, current_day, daily_average.value()))
                {
                    cerr << "Cannot save daily average\n";
                    return 1;
                }
            }
            if (!prune_daily_log(daily_log, received_at))
            {
                cerr << "Cannot clean daily.log\n";
                return 1;
            }

            daily_average.reset();
            current_day = new_day;
        }

        if (chrono::steady_clock::now() >= next_cleanup)
        {
            if (!prune_measurements_log(measurements_log, received_at))
            {
                cerr << "Cannot clean measurements.log\n";
                return 1;
            }
            if (!prune_hourly_log(hourly_log, received_at))
            {
                cerr << "Cannot clean hourly.log\n";
                return 1;
            }
            if (!prune_daily_log(daily_log, received_at))
            {
                cerr << "Cannot clean daily.log\n";
                return 1;
            }
            next_cleanup = chrono::steady_clock::now() + chrono::minutes(1);
        }

        if (chunk.empty())
        {
            continue;
        }

        pending += chunk;

        size_t newline_pos;

        while ((newline_pos = pending.find('\n')) != string::npos)
        {
            string line = pending.substr(0, newline_pos);
            pending.erase(0, newline_pos + 1);

            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }

            double temperature;

            if (!parse_temperature(line, temperature))
            {
                cerr << "Invalid temperature: " << line << '\n';
                continue;
            }

            Measurement measurement{received_at, temperature};

            if (!write_measurement(measurements_log, measurement))
            {
                return 1;
            }
            hourly_average.add(measurement.temperature);
            daily_average.add(measurement.temperature);
        }
    }
}
