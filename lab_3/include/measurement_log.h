#ifndef MEASUREMENT_LOG_H
#define MEASUREMENT_LOG_H

#include "temperature.h"

#include <chrono>
#include <fstream>

bool open_measurements_log(std::ofstream& log);

bool prune_measurements_log(
    std::ofstream& log,
    std::chrono::system_clock::time_point now);

bool write_measurement(std::ofstream& log, const Measurement& measurement);

bool open_hourly_log(std::ofstream& log);

bool prune_hourly_log(
    std::ofstream& log,
    std::chrono::system_clock::time_point now);

bool write_hourly_average(
    std::ofstream& log,
    std::chrono::system_clock::time_point hour,
    double average);

#endif
