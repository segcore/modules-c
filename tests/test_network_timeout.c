#include "testing.h"
#include "network.h"

#define PORT 42097

bool setup_connection(NetHandle* client, NetHandle* server, NetListener* listener)
{
    net_init(client);
    net_init(server);
    net_init_listener(listener);

    enum NetErrorCode ec = NETERROR_NONE;
    TEST_MSG(TEST_EQ(ec = net_listen(listener, "127.0.0.1", PORT), NETERROR_NONE), "Listening");
    ec = net_connect(client, "127.0.0.1", PORT, 0);
    if (!TEST_MSG(ec == NETERROR_NONE || ec == NETERROR_CONNECTING, "Should connect")) {
        TEST_LOG("Error code was %d (%s)\n", (int)ec, net_strerror(ec));
    }
    TEST_MSG(net_wait(client->socket, WAIT_WRITE, 50), "Waiting for connect to succeed");
    TEST_MSG((ec = net_connect(client, "127.0.0.1", PORT, 0)) == NETERROR_NONE, "Ensure connect successful");

    TEST_MSG((ec = net_accept(listener, server, 0)) == NETERROR_NONE, "Server should successfully accept the connection");

    return ec == NETERROR_NONE;
}


static enum NetErrorCode send_until_error(NetHandle* net, const void* data, size_t size, size_t* bytes_sent, unsigned flags, int timeout_ms)
{
    for(;;) {
        enum NetErrorCode ec = net_send(net, data, size, bytes_sent, flags, timeout_ms);
        if (ec != NETERROR_NONE) return ec;
    }
}


int main(int argc, char* argv[])
{
    tests_arg_parse(&argc, &argv);
    NetHandle client;
    NetHandle server;
    NetListener listener;
    enum NetErrorCode ec = NETERROR_NONE;

    unsigned char mydata[1000];
    for (size_t i = 0; i < ARRAY_LENGTH(mydata); i++) {
        mydata[i] = (unsigned char)i;
    }

    if (setup_connection(&client, &server, &listener)) {

        size_t sent_total = 0;
        size_t sent_once = 0;
        int timeout = 0;
        for(size_t attempt = 0; attempt < 999777666; attempt++) {
            ec = net_send(&client, mydata, sizeof(mydata), &sent_once, 0, 0);
            sent_total += sent_once;
            if (ec == NETERROR_NONE) {
                // TEST_PASS("Found '%s' at attempt %zu with %zu bytes sent", net_strerror(ec), attempt, sent_total);
            } else if (ec == NETERROR_SEND_PARTIAL) {
                TEST_PASS("Found '%s' at attempt %zu with %zu bytes sent", net_strerror(ec), attempt, sent_total);
                break;
            }
        }

        if (ec == NETERROR_SEND_PARTIAL) {
            double begin;
            begin = net_monotonic_time();
            TEST_EQ(net_send(&client, mydata, sizeof(mydata), &sent_once, 0, 0), NETERROR_WOULD_BLOCK);
            TEST_LEF(net_monotonic_time() - begin, 50/1000.0);
            begin = net_monotonic_time();
            TEST_EQ(net_send(&client, mydata, sizeof(mydata), &sent_once, 0, 100), NETERROR_WOULD_BLOCK);
            TEST_GEF(net_monotonic_time() - begin, 50/1000.0);

            unsigned char rx[1];
            TEST_EQ(net_receive(&server, rx, sizeof(rx), NULL, 0), NETERROR_NONE);

            begin = net_monotonic_time();
            TEST_EQ(send_until_error(&client, mydata, sizeof(mydata), &sent_once, 0, 100), NETERROR_SEND_PARTIAL);
            TEST_GEF(net_monotonic_time() - begin, 50/1000.0);

            begin = net_monotonic_time();
            TEST_EQ(send_until_error(&client, mydata, sizeof(mydata), &sent_once, 0, 0), NETERROR_WOULD_BLOCK);
            TEST_LEF(net_monotonic_time() - begin, 50/1000.0);
        }
    }
    return tests_end();
}
