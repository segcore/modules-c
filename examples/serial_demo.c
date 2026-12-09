#include "serial.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    enum SerialErrorCode ec = SERERROR_NONE;
    SerialHandle port = {0};
    SerialConfig config = {0};
    config.baud_rate = 115200;
    config.parity = SERIAL_PARITY_ODD;

    const char* port_name = "/dev/ttyS0"; // or "COM12" on Windows
    if (argc > 1) port_name = argv[1];

    ec = serial_open(&port, port_name, &config);
    if (ec == SERERROR_NONE) {
        printf("Opened '%s'\n", port_name);
    } else {
        printf("Error opening: '%s' - %s\n", port_name, serial_strerror(ec));
        serial_close(&port);
        return 1;
    }

    char sendbuf[128] = {0};
    char recvbuf[128] = {0};
    for (size_t i = 0; i < sizeof(sendbuf); i++) sendbuf[i] = i;

    size_t receive_count = 0;

    ec = serial_send(port, sendbuf, sizeof(sendbuf), NULL);
    if (ec == SERERROR_NONE) {
        printf("Sent %zu bytes\n", sizeof(sendbuf));
    } else {
        printf("Send error: %s\n", serial_strerror(ec));
    }

    printf("Waiting for data to arrive on the serial port...\n");
    if (serial_wait(port, WAIT_READ, 5000)) {
        printf("Looks like data is available\n");
    } else {
        printf("Wait timed out\n");
    }

    ec = serial_receive(port, recvbuf, sizeof(recvbuf), &receive_count);
    if (ec == SERERROR_NONE) {
        printf("Received %zu bytes\n", receive_count);
    } else if (ec == SERERROR_WOULD_BLOCK) {
        printf("No bytes available\n");
    } else {
        printf("Error in receive: %s\n", serial_strerror(ec));
    }

    serial_close(&port);
    return 0;
}
