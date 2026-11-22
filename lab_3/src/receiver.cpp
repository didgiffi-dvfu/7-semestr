#include "serial_port.h"

#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: receiver PORT\n";
        return 1;
    }

    SerialPort port;
    SerialSettings settings;

    if (!port.open(argv[1], settings))
    {
        std::cerr << "Cannot open port\n";
        return 1;
    }

    std::cout << "Waiting for temperature...\n" << std::flush;

    // Незавершённое сообщение сохраняется между чтениями из порта.
    std::string pending;

    while (true)
    {
        std::string chunk;

        if (!port.read(chunk))
        {
            std::cerr << "Read failed\n";
            return 1;
        }

        if (chunk.empty())
        {
            continue;
        }

        pending += chunk;

        std::size_t newline_pos;

        while ((newline_pos = pending.find('\n')) != std::string::npos)
        {
            std::string line = pending.substr(0, newline_pos);
            pending.erase(0, newline_pos + 1);

            // Поддерживаем окончания строк как \n, так и \r\n.
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }

            std::cout << "Complete message: " << line << std::endl;
        }
    }
}
