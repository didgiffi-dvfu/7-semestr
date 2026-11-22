#ifndef TEMPERATURE_H
#define TEMPERATURE_H


#include <chrono>

struct Measurement
{
    std::chrono::system_clock::time_point timestamp;
    double temperature;
};


#endif