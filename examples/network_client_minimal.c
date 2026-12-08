#include "network.h"
#include <stdio.h>
#include <string.h>

int main() {
    const char* server_ip = "127.0.0.1";
    uint16_t remote_port = 42002;

    ///// Client connecting to a server
    enum NetErrorCode ec = NETERROR_NONE;

    // init
    NetHandle client;
    net_init(&client);

    // connect
    printf("Connecting to %s:%hu...\n", server_ip, remote_port);
    ec = net_connect(&client, server_ip, remote_port, -1);
    if (ec != NETERROR_NONE) {
        fprintf(stderr, "Connect failed: %s\n", net_strerror(ec));
        return 1;
    }
    printf("Connected!\n");

    // send
    const char* data_to_send = "client says hello!";
    printf("> Sending: %s\n", data_to_send);
    ec = net_send(&client, data_to_send, strlen(data_to_send), NULL, 0, 0);
    if (ec != NETERROR_NONE) {
        fprintf(stderr, "Failed to send data: %s\n", net_strerror(ec));
        return 1;
    }

    // receive
    int timeout = 1000; // Max timeout in milliseconds
    char buf[1024];
    size_t rx_count = 0;
    ec = net_receive(&client, buf, sizeof(buf), &rx_count, timeout);
    if (ec == NETERROR_NONE) {
        printf("< Received: %.*s\n", (int)rx_count, buf);
    } else {
        printf("* First receive failed: %s\n", net_strerror(ec));
    }

    // close
    printf("* Closing socket\n");
    net_close_handle(&client);
    return 0;
}
