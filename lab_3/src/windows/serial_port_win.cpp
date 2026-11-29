#include "serial_port.h"

using namespace std;

SerialPort::SerialPort() = default;

SerialPort::~SerialPort()
{
    close();
}

bool SerialPort::is_open() const
{
    return handle_ != INVALID_HANDLE_VALUE;
}

void SerialPort::close()
{
    if (!is_open())
    {
        return;
    }

    CloseHandle(handle_);
    handle_ = INVALID_HANDLE_VALUE;
}

bool SerialPort::open(const string& name, const SerialSettings& /*settings*/)
{
    if (is_open() || name.empty())
    {
        return false;
    }

    string port_name = name;
    if (port_name.compare(0, 4, "\\\\.\\") != 0)
    {
        port_name = "\\\\.\\" + port_name;
    }

    handle_ = CreateFileA(
        port_name.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        0,
        nullptr);

    return is_open();
}
