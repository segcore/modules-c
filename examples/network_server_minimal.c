#include "network.h"
#include <stdio.h>
#include <string.h>

int main() {
    ///// Server receiving client connections
    const char* local_ip = "127.0.0.1";
    uint16_t local_port = 42002;
    enum NetErrorCode ec = NETERROR_NONE;

    // init
    NetListener server;
    net_init_listener(&server);

    // listen
    printf("Attempt to listen on %s:%hu...\n", local_ip, local_port);
    ec = net_listen(&server, local_ip, local_port);
    if (ec != NETERROR_NONE) {
        printf("! Failed to listen on %s:%hu - %s\n", local_ip, local_port, net_strerror(ec));
        if (ec == NETERROR_SOCKET_BIND) {
            printf("  Maybe the port is in use?\n");
        }
        return 1;
    }
    printf("Listen success\n");

    while (true) {
        // accept - new client connections
        NetHandle new_client;
        ec = net_accept(&server, &new_client, -1 /* timeout */);
        if (ec == NETERROR_NONE) {
            printf("\n* A new client has connected to us! socket %d\n", (int)new_client.socket);

            // send
            const char* message_to_send = "server says hello!";
            printf("> Sending: %s\n", message_to_send);
            ec = net_send(&new_client, message_to_send, strlen(message_to_send), NULL, 0, 0);
            if (ec != NETERROR_NONE) {
                printf("Failed to send bytes to client on socket %d\n", (int)new_client.socket);
            }

            // receive
            char buf[1024];
            size_t rx_once = 0;
            ec = net_receive(&new_client, buf, sizeof(buf), &rx_once, 10000);
            if (ec == NETERROR_NONE) {
                printf("< Received: %.*s\n", (int)rx_once, buf);
            }
            printf("* Closing socket %d\n\n", (int)new_client.socket);
            net_close_handle(&new_client);
        } else if(ec == NETERROR_ACCEPT_WAITING) {
            printf("Waiting for someone to connect...\n");
            net_wait(server.listener, WAIT_ANY, 10000);
        } else {
            fprintf(stderr, "Accept failed. Probably fatal. Stopping. Error: %s\n", net_strerror(ec));
            break; // close and exit with failure
        }
    }

    net_close_listener(&server);

    // It is usually an infinite loop, as long as things succeed.
    // So if we get here, it is a failure.
    return 1;
}
