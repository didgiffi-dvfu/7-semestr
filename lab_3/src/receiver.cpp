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

        std::cout << chunk << std::flush;
    }
}
