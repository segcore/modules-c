#include "network.h"
#include <stdio.h>
#include <string.h>

int main() {
    const char* server_ip = "127.0.0.1";
    uint16_t remote_port = 42002;

    ///// Client connecting to a server
    enum NetErrorCode ec = NETERROR_NONE;
    NetHandle client;
    net_init(&client);
    while (true) {
        int timeout = 500; // -1 for infinite, 0 for no wait, >0 for milliseconds
        printf("Connecting to %s:%hu...\n", server_ip, remote_port);
        ec = net_connect(&client, server_ip, remote_port, timeout);
        if (ec == NETERROR_NONE) {
            // Connected!
            printf("Connected to %s:%hu\n", server_ip, remote_port);
            break;
        } else if(ec != NETERROR_CONNECTING) {
            fprintf(stderr, "Failed to connect: %s\n", net_strerror(ec));
            return 1;
        } else {
            // Still connecting. Can come back later and re-call net_connect() on the same socket
            // Most useful when just initiated a connect() with timeout of 0.
            printf("Still connecting... ec: %s\n", net_strerror(ec));
        }
    }

    for (int send_count = 1; send_count <= 5; send_count++) {
        // now connected, so send/receive data
        char send_buf[256];
        snprintf(send_buf, sizeof(send_buf), "Hello from me, number %d", send_count);
        printf("> Sending: %s\n", send_buf);
        ec = net_send(&client, send_buf, strlen(send_buf), NULL, 0, 0);
        if (ec != NETERROR_NONE) {
            fprintf(stderr, "Failed to sent data: %s\n", net_strerror(ec));
            break;
        }

        // Receive bytes for a while...
        double time_begin = net_monotonic_time();
        double now = time_begin;
        while (now - time_begin < 5.0) {
            int timeout = (int)((now - time_begin) * 1000) + 1;
            char buf[1024];
            size_t rx_count = 0;
            ec = net_receive(&client, buf, sizeof(buf), &rx_count, timeout);
            if (ec == NETERROR_NONE) {
                printf("< Received: %.*s\n", (int)rx_count, buf);
            }
            now = net_monotonic_time();
        }
    }

    // We're done reading. We can "do the right thing" and half-close the read end.
    // It helps TCP to shutdown "correctly" (without losing data which may be in transit)
    net_shutdown(&client, NET_SHUTDOWN_READ);

    ec = net_send(&client, "Got to go, bye!", strlen("Got to go, bye!"), NULL, 0, 0);
    if (ec == NETERROR_NONE) {
        printf("> Sent final goodbyes\n");
    } else {
        printf("* Failed to send final goodbye: %s\n", net_strerror(ec));
    }

    // Finished writing too.
    net_shutdown(&client, NET_SHUTDOWN_WRITE);

    // We can wait for the server to TCP-acknowledge all of our data
    // and close the connection before we cut it from our side
    if (net_wait(client.socket, WAIT_ERROR, 100)) {
        printf("* Orderly shutdown complete.\n");
    } else {
        printf("* Shutdown wait timeout.\n");
    }

    // Done, close it.
    printf("* Closing socket\n");
    net_close_handle(&client);
    return 0;
}
