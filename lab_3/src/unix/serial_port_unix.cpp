#include "serial_port.h"

#include <unistd.h>
#include <fcntl.h>

SerialPort::SerialPort() = default;

SerialPort::~SerialPort()
{
    close();
}

bool SerialPort::is_open() const
{
    return handle_ != -1;
}

void SerialPort::close()
{
    if (!is_open())
    {
        return;
    }

    ::close(handle_);
    handle_ = -1;
}

bool SerialPort::open(const std::string& name,
                      const SerialSettings& settings)
{
    if (is_open())
    {
        return false;
    }

    handle_ = ::open(name.c_str(), O_RDWR | O_NOCTTY);

    if (handle_ == -1)
    {
        return false;
    }

    return true;
}