#include "serial_port.h"

#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <cerrno>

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

    termios options{};

    if (tcgetattr(handle_, &options) == -1)
    {
        close();
        return false;
    }
    speed_t speed;

    switch (settings.baud_rate)
    {
        case 4800:   speed = B4800;   break;
        case 9600:   speed = B9600;   break;
        case 19200:  speed = B19200;  break;
        case 38400:  speed = B38400;  break;
        case 57600:  speed = B57600;  break;
        case 115200: speed = B115200; break;

        default:
            close();
            return false;
    }

    if (cfsetispeed(&options, speed) == -1 ||
        cfsetospeed(&options, speed) == -1)
    {
        close();
        return false;
    }

        // Пока наша программа поддерживает только режим 8N1.
    if (settings.data_bits != 8 ||
        settings.parity_enabled ||
        settings.stop_bits != 1)
    {
        close();
        return false;
    }

    // 8 бит данных.
    options.c_cflag &= ~CSIZE;
    options.c_cflag |= CS8;

    // Без бита чётности.
    options.c_cflag &= ~PARENB;

    // Один стоповый бит.
    options.c_cflag &= ~CSTOPB;

        // Отключаем терминальную обработку.
    options.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);

    // Отключаем преобразования входящих данных.
    options.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP |
                         INLCR | IGNCR | ICRNL | INPCK | IGNPAR);

    // Отключаем преобразования исходящих данных.
    options.c_oflag &= ~OPOST;
    

        // Пока управление потоком не поддерживаем.
    if (settings.flow_control_enabled)
    {
        close();
        return false;
    }

    // Отключаем программное управление потоком.
    options.c_iflag &= ~(IXON | IXOFF | IXANY);

    // Отключаем аппаратное управление RTS/CTS.
#ifdef CRTSCTS
    options.c_cflag &= ~CRTSCTS;
#endif

    // Включаем приём и не требуем сигнала наличия модема.
    options.c_cflag |= CREAD | CLOCAL;

    options.c_cc[VMIN] = 0;
    options.c_cc[VTIME] = 10;

    if (tcsetattr(handle_, TCSANOW, &options) == -1)
    {
        close();
        return false;
    }
    return true;
}

bool SerialPort::read(std::string& chunk)
{
    chunk.clear();

    if (!is_open())
    {
        return false;
    }

    char buffer[256];
    ssize_t bytes_read;

    do
    {
        bytes_read = ::read(handle_, buffer, sizeof(buffer));
    }
    while (bytes_read == -1 && errno == EINTR);

    if (bytes_read == -1)
    {
        return false;
    }

    chunk.assign(buffer, static_cast<std::size_t>(bytes_read));
    return true;
}

bool SerialPort::write(const std::string& data)
{
    if (!is_open())
    {
        return false;
    }

    std::size_t total_written = 0;

    while (total_written < data.size())
    {
        ssize_t written = ::write(
            handle_,
            data.data() + total_written,
            data.size() - total_written
        );

        if (written == -1)
        {
            if (errno == EINTR)
            {
                continue;
            }

            return false;
        }

        if (written == 0)
        {
            return false;
        }

        total_written += static_cast<std::size_t>(written);
    }

    return true;
}