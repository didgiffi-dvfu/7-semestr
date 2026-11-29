#ifndef SERIAL_PORT_H
#define SERIAL_PORT_H

#include <string>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

struct SerialSettings
{
    int baud_rate = 115200;
    int data_bits = 8;
    int stop_bits = 1;
    bool parity_enabled = false;
    bool flow_control_enabled = false;
};

class SerialPort
{
public:
    SerialPort();
    ~SerialPort();

    SerialPort(const SerialPort&) = delete;
    SerialPort& operator=(const SerialPort&) = delete;

    bool open(const std::string& name,
              const SerialSettings& settings);
    void close();

    bool is_open() const;

    bool read(std::string& chunk);
    bool write(const std::string& data);

private:
    #if defined(_WIN32)
        HANDLE handle_ = INVALID_HANDLE_VALUE;
    #else
        int handle_ = -1;
    #endif
};

#endif
