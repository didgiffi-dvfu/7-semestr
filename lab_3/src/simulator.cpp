#include "serial_port.h"

#include <chrono>
#include <iostream>
#include <thread>

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: simulator PORT\n";
        return 1;
    }

    SerialPort port;
    SerialSettings settings;

    if (!port.open(argv[1], settings))
    {
        std::cerr << "Cannot open port\n";
        return 1;
    }

    auto next_send = std::chrono::steady_clock::now();

    while (true)
    {
        const std::string message = "23.50\n";

        if (!port.write(message))
        {
            std::cerr << "Write failed\n";
            return 1;
        }

        std::cout << "Sent: " << message << std::flush;

        next_send += std::chrono::seconds(1);
        std::this_thread::sleep_until(next_send);
    }
}
