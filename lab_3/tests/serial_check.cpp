#include "serial_port.h"

#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    if (argc != 3)
    {
        std::cerr << "Usage: serial_check PORT_A PORT_B\n";
        return 1;
    }

    SerialSettings settings;
    SerialPort sender;
    SerialPort receiver;

    if (!sender.open(argv[1], settings))
    {
        std::cerr << "Cannot open sender port\n";
        return 1;
    }

    if (!receiver.open(argv[2], settings))
    {
        std::cerr << "Cannot open receiver port\n";
        return 1;
    }

    const std::string message = "23.50\n";

    if (!sender.write(message))
    {
        std::cerr << "Write failed\n";
        return 1;
    }

    std::string received;

    for (int attempt = 0;
         attempt < 5 && received.size() < message.size();
         ++attempt)
    {
        std::string chunk;

        if (!receiver.read(chunk))
        {
            std::cerr << "Read failed\n";
            return 1;
        }

        received += chunk;
    }

    if (received != message)
    {
        std::cerr << "FAIL: received data differs from message\n";
        return 1;
    }

    std::cout << "OK: received " << received.size()
              << " bytes: " << received;
    return 0;
}