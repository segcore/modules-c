#include "network.h"
#include <stdio.h>
#include <string.h>

#define ARRAY_LENGTH(x) (sizeof ((x)) / sizeof ((x)[0]))

int main() {
    ///// Server receiving client connections
    const char* local_ip = "127.0.0.1";
    uint16_t local_port = 42002;
    enum NetErrorCode ec = NETERROR_NONE;

    NetListener server;
    net_init_listener(&server);

    // Start listening
    printf("Attempt to listen on %s:%hu...\n", local_ip, local_port);
    ec = net_listen(&server, local_ip, local_port);
    if (ec != NETERROR_NONE) {
        printf("! Failed to listen on %s:%hu - %s\n", local_ip, local_port, net_strerror(ec));
        if (ec == NETERROR_SOCKET_BIND) {
            printf("  Maybe the port is in use?\n");
        }
        return 1;
    }


    NetHandle clients[32] = {0};
    size_t clients_count = 0;

    while (true) {
        // Accept new connections
        {
            NetHandle new_client;
            int loop_time_milliseconds = 100;
            ec = net_accept(&server, &new_client, loop_time_milliseconds);
            if (ec == NETERROR_NONE) {
                if (clients_count < ARRAY_LENGTH(clients)) {
                    clients[clients_count++] = new_client;
                    printf("\n* A new client has connected to us! socket %d. New client count: %zu\n", (int)new_client.socket, clients_count);
                } else {
                    fprintf(stderr, "Too many clients active (%zu). Closing new connection at socket %d.\n", clients_count, (int)new_client.socket);
                    net_close_handle(&new_client);
                }
            } else if(ec == NETERROR_ACCEPT_WAITING) {
                // OK - just timed out
            } else {
                fprintf(stderr, "Accept failed. Probably fatal. Stopping. Error: %s\n", net_strerror(ec));
                break;
            }
        }

        // Check all clients for incoming data
        for (size_t i = 0; i < clients_count; ) {
            NetHandle* client = &clients[i];

            char buffer[1024];
            size_t receive_count = 0;
            ec = net_receive(client, buffer, sizeof(buffer), &receive_count, 0);
            if (ec == NETERROR_NONE) {
                printf("< received on socket(%d): %.*s\n", (int)client->socket, (int)receive_count, buffer);

                // Got some data, send it to all clients
                for (size_t j = 0; j < clients_count; j++) {
                    NetHandle* destination = &clients[j];
                    char author[32];
                    snprintf(author, sizeof(author), "user%d: ", (int)client->socket);

                    printf("> send to socket(%d): %s%.*s\n", (int)destination->socket, author, (int)receive_count, buffer);

                    // We'll catch the send error on the second send
                    (void)net_send(destination, author, strlen(author), NULL, NET_CORK, 0);
                    ec = net_send(destination, buffer, receive_count, NULL, 0, 0);
                    if (ec != NETERROR_NONE) {
                        fprintf(stderr, "warning: failed to send to socket %d\n", (int)destination->socket);
                    }
                }
            } else if (ec == NETERROR_WOULD_BLOCK) {
                // Nothing available, move on.
            } else {
                // Error, let's remove this client
                printf("* removing client, socket(%d) due to error code: %s\n", (int)client->socket, net_strerror(ec));
                net_close_handle(client);
                // un-ordered remove
                clients[i] = clients[clients_count - 1];
                clients_count--;
                continue;
            }
            i += 1;
        }
    }

    net_close_listener(&server);

    // We only get here if accepting failed, so we return a failure code.
    return 1;
}
