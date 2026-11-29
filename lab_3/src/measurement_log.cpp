#include "measurement_log.h"
#include "file_operations.h"
#include "os_time.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <sstream>
#include <string>

using namespace std;

bool open_measurements_log(ofstream& log)
{
    log.open("measurements.log", ios::app);
    if (!log)
    {
        return false;
    }

    log.imbue(locale::classic());
    log << setprecision(numeric_limits<double>::max_digits10);
    return true;
}

bool open_hourly_log(ofstream& log)
{
    log.open("hourly.log", ios::app);
    if (!log)
    {
        return false;
    }

    log.imbue(locale::classic());
    log << setprecision(numeric_limits<double>::max_digits10);
    return true;
}

bool write_hourly_average(
    ofstream& log,
    chrono::system_clock::time_point hour,
    double average)
{
    time_t timestamp = chrono::system_clock::to_time_t(hour);
    tm utc{};
    if (!timestamp_to_utc(timestamp, utc))
    {
        cerr << "Cannot format hour\n";
        return false;
    }

    log << put_time(&utc, "%Y-%m-%d %H:%M:%S")
        << " UTC | " << average << " C\n";
    log.flush();
    if (!log)
    {
        cerr << "Cannot write to hourly.log\n";
        return false;
    }

    cout << "Hourly average | "
         << put_time(&utc, "%Y-%m-%d %H:%M:%S")
         << " UTC | " << average << " C" << endl;

    return static_cast<bool>(cout);
}

bool open_daily_log(ofstream& log)
{    log.open("daily.log", ios::app);
    if (!log)
    {
        return false;
    }

    log.imbue(locale::classic());
    log << setprecision(numeric_limits<double>::max_digits10);
    return true;
}

bool write_daily_average(
    ofstream& log,
    chrono::system_clock::time_point day,
    double average)
{
    time_t timestamp = chrono::system_clock::to_time_t(day);
    tm utc{};
    if (!timestamp_to_utc(timestamp, utc))
    {
        cerr << "Cannot format day\n";
        return false;
    }

    log << put_time(&utc, "%Y-%m-%d %H:%M:%S")
        << " UTC | " << average << " C\n";
    log.flush();
    if (!log)
    {
        cerr << "Cannot write to daily.log\n";
        return false;
    }

    cout << "Daily average | " << put_time(&utc, "%Y-%m-%d")
         << " UTC | " << average << " C" << endl;
    return static_cast<bool>(cout);
}

static bool prune_log(
    ofstream& log,
    const string& path,
    time_t cutoff,
    time_t before = numeric_limits<time_t>::max())
{
    const string temporary_path = path + ".tmp";

    log.close();
    if (!log)
    {
        return false;
    }

    ifstream input(path);
    ofstream output(temporary_path, ios::trunc);
    if (!input || !output)
    {
        return false;
    }

    bool removed = false;
    string line;
    while (getline(input, line))
    {
        tm utc{};
        istringstream date(line.substr(0, 19));
        date.imbue(locale::classic());
        date >> get_time(&utc, "%Y-%m-%d %H:%M:%S");

        if (date.fail() || line.size() < 26 || line.substr(19, 7) != " UTC | ")
        {
            cerr << "Invalid timestamp in " << path << '\n';
            return false;
        }

        time_t timestamp;
        if (!utc_to_timestamp(utc, timestamp))
        {
            return false;
        }

        if (timestamp >= cutoff && timestamp < before)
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
        error_code error;
        filesystem::remove(temporary_path, error);
        if (error)
        {
            return false;
        }
    }

    log.open(path, ios::app);
    return static_cast<bool>(log);
}

bool prune_measurements_log(
    ofstream& log,
    chrono::system_clock::time_point now)
{
    time_t cutoff = chrono::system_clock::to_time_t(now - chrono::hours(24));
    return prune_log(log, "measurements.log", cutoff);
}

bool prune_hourly_log(
    ofstream& log,
    chrono::system_clock::time_point now)
{
    time_t timestamp = chrono::system_clock::to_time_t(now);
    tm date{};
    if (!timestamp_to_utc(timestamp, date))
    {
        return false;
    }

    int current_day = date.tm_mday;
    date.tm_mday = 1;
    time_t first_day;
    if (!utc_to_timestamp(date, first_day))
    {
        return false;
    }

    tm previous_month{};
    if (!timestamp_to_utc(first_day - 24 * 60 * 60, previous_month))
    {
        return false;
    }
    previous_month.tm_mday = min(current_day, previous_month.tm_mday);

    time_t cutoff;
    if (!utc_to_timestamp(previous_month, cutoff))
    {
        return false;
    }
    return prune_log(log, "hourly.log", cutoff);
}

bool prune_daily_log(
    ofstream& log,
    chrono::system_clock::time_point now)
{
    time_t timestamp = chrono::system_clock::to_time_t(now);
    tm date{};
    if (!timestamp_to_utc(timestamp, date))
    {
        return false;
    }

    date.tm_mon = 0;
    date.tm_mday = 1;
    date.tm_hour = 0;
    date.tm_min = 0;
    date.tm_sec = 0;

    time_t year_start;
    if (!utc_to_timestamp(date, year_start))
    {
        return false;
    }

    ++date.tm_year;
    time_t next_year_start;
    if (!utc_to_timestamp(date, next_year_start))
    {
        return false;
    }

    return prune_log(log, "daily.log", year_start, next_year_start);
}

bool write_measurement(ofstream& log, const Measurement& measurement)
{
    time_t timestamp = chrono::system_clock::to_time_t(measurement.timestamp);
    tm utc{};
    if (!timestamp_to_utc(timestamp, utc))
    {
        cerr << "Cannot format measurement time\n";
        return false;
    }

    log << put_time(&utc, "%Y-%m-%d %H:%M:%S")
        << " UTC | " << measurement.temperature << " C\n";
    log.flush();
    if (!log)
    {
        cerr << "Cannot write to measurements.log\n";
        return false;
    }

    cout << put_time(&utc, "%Y-%m-%d %H:%M:%S")
         << " UTC | " << measurement.temperature << " C" << endl;
    return true;
}
