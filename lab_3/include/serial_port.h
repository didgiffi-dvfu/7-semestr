#ifndef SERIAL_PORT_H
#define SERIAL_PORT_H

struct SerialSettings
{
    int baud_rate = 115200;
    int data_bits = 8;
    int stop_bits = 1;
    bool parity_enabled = false;
    bool flow_control_enabled = false;
};

#endif