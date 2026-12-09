#include "testing.h"
#include "serial.h"
#include "pty_lib.h"

int main(int argc, char* argv[])
{
    tests_arg_parse(&argc, &argv);

    test_section_name("setup");
    int fdpair[2];
    REQUIRE(pty_pair(fdpair));

    SerialHandle s1 = fdpair[0];
    SerialHandle s2 = fdpair[1];
    SerialConfig config = {0};
    config.baud_rate = 9600;

    char transmit[280];
    char receive[300];
    for (size_t i = 0; i < sizeof(transmit); i++) transmit[i] = i;
    for (size_t i = 0; i < sizeof(receive); i++) receive[i] = 0xcd;
    size_t bytes_sent = 0;
    size_t bytes_received = 0;

    test_section_name("open serial ports");
    REQUIRE(TEST_EQ(serial_open(&s1, NULL, &config), SERERROR_NONE));
    REQUIRE(TEST_EQ(serial_open(&s2, NULL, &config), SERERROR_NONE));

    test_section_name("send 1 -> 2");
    TEST_EQ(serial_send(s1, transmit, sizeof(transmit), &bytes_sent), SERERROR_NONE);
    TEST_EQ(bytes_sent, sizeof(transmit));
    pty_forward(s1, s2);
    TEST(serial_wait(s2, WAIT_READ, 10));
    TEST_EQ(serial_receive(s2, receive, sizeof(receive), &bytes_received), SERERROR_NONE);
    TEST_EQ(bytes_received, bytes_sent);
    TEST_ARRAY_EQ(transmit, receive, bytes_sent, bytes_received);

    TEST(!serial_wait(s1, WAIT_READ, 10));
    TEST(!serial_wait(s2, WAIT_READ, 10));

    test_section_name("send 2 -> 1");
    TEST_EQ(serial_send(s2, transmit, sizeof(transmit), &bytes_sent), SERERROR_NONE);
    TEST_EQ(bytes_sent, sizeof(transmit));
    pty_forward(s2, s1);
    TEST(serial_wait(s1, WAIT_READ, 10));
    TEST_EQ(serial_receive(s1, receive, sizeof(receive), &bytes_received), SERERROR_NONE);
    TEST_EQ(bytes_received, bytes_sent);
    TEST_ARRAY_EQ(transmit, receive, bytes_sent, bytes_received);

    test_section_name("shutdown");
    TEST(serial_close(&s1));
    TEST(serial_close(&s2));

    return tests_end();
}
