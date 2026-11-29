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

bool SerialPort::open(const string& name, const SerialSettings& settings)
{
    if (is_open() || name.empty())
    {
        return false;
    }

    if (settings.data_bits != 8 || settings.stop_bits != 1 ||
        settings.parity_enabled || settings.flow_control_enabled)
    {
        return false;
    }

    switch (settings.baud_rate)
    {
        case 4800:
        case 9600:
        case 19200:
        case 38400:
        case 57600:
        case 115200:
            break;
        default:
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

    if (!is_open())
    {
        return false;
    }

    DCB options{};
    options.DCBlength = sizeof(DCB);
    if (!GetCommState(handle_, &options))
    {
        close();
        return false;
    }

    options.BaudRate = static_cast<DWORD>(settings.baud_rate);
    options.ByteSize = 8;
    options.Parity = NOPARITY;
    options.StopBits = ONESTOPBIT;
    options.fBinary = TRUE;
    options.fParity = FALSE;

    options.fOutxCtsFlow = FALSE;
    options.fOutxDsrFlow = FALSE;
    options.fDtrControl = DTR_CONTROL_DISABLE;
    options.fRtsControl = RTS_CONTROL_DISABLE;
    options.fDsrSensitivity = FALSE;
    options.fOutX = FALSE;
    options.fInX = FALSE;

    options.fErrorChar = FALSE;
    options.fNull = FALSE;
    options.fAbortOnError = FALSE;

    if (!SetCommState(handle_, &options))
    {
        close();
        return false;
    }

    // COMMTIMEOUTS — ограничения времени ожидания операций с портом.
    COMMTIMEOUTS timeouts{};
    timeouts.ReadIntervalTimeout = 0;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.ReadTotalTimeoutConstant = 1000;
    timeouts.WriteTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 1000;

    if (!SetCommTimeouts(handle_, &timeouts))
    {
        close();
        return false;
    }

    return true;
}

bool SerialPort::read(string& chunk)
{
    chunk.clear();

    if (!is_open())
    {
        return false;
    }

    char buffer[256];
    DWORD bytes_read = 0;

    if (!ReadFile(handle_, buffer, sizeof(buffer), &bytes_read, nullptr))
    {
        return false;
    }

    chunk.assign(buffer, bytes_read);
    return true;
}

bool SerialPort::write(const string& data)
{
    if (!is_open())
    {
        return false;
    }

    size_t total_written = 0;
    while (total_written < data.size())
    {
        size_t remaining = data.size() - total_written;
        DWORD bytes_to_write = 256;
        if (remaining < bytes_to_write)
        {
            bytes_to_write = static_cast<DWORD>(remaining);
        }

        DWORD bytes_written = 0;
        if (!WriteFile(handle_, data.data() + total_written,
                       bytes_to_write, &bytes_written, nullptr))
        {
            return false;
        }

        if (bytes_written == 0)
        {
            return false;
        }

        total_written += bytes_written;
    }

    return true;
}
