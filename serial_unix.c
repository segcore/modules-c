// #define _BSD_SOURCE
#include <errno.h>
#include <string.h>
#include <sys/poll.h>
#include <termios.h>
#include <unistd.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <assert.h>
#include <stdbool.h>
#include "serial.h"


/// ALLOW_CLOSING_STDIN: 0 disable, 1 allow, 2 assert - when closing file descriptor 0
#ifndef ALLOW_CLOSING_STDIN
    #define ALLOW_CLOSING_STDIN 0
#endif


static speed_t convert_to_speed(int baud_rate);

enum SerialErrorCode serial_open(SerialHandle* out_serial, const char* path, const SerialConfig* config)
{
    enum SerialErrorCode ec = SERERROR_NONE;
    int fd = -1;
    int opened_fd = -1;
    if (path == NULL) {
        // Use an existing file descriptor as the terminal input
        fd = *out_serial;
        if (fd == -1) {
            return SERERROR_CONFIGURE_INVALID_DEVICE;
        }
    } else {
        fd = open(path, O_RDWR | O_CLOEXEC | O_NONBLOCK | O_NOCTTY);
        opened_fd = fd;
        *out_serial = fd;
        if (fd == -1) {
            return SERERROR_OPEN_FAILED;
        }
    }

    if (config != NULL) {
        struct termios termios = {0};
        if (tcgetattr(fd, &termios) == -1) {
            close(opened_fd);
            return SERERROR_READ_CONFIG;
        }

        termios.c_iflag |= IGNBRK;
        termios.c_iflag &=~ (IGNPAR | PARMRK | INPCK | ISTRIP | INLCR | IGNCR | ICRNL | IUCLC | IXON | IXOFF | IMAXBEL | IUTF8);

        termios.c_oflag |= 0;
        termios.c_oflag &=~ (OPOST | OLCUC | ONLCR | OCRNL | ONOCR | ONLRET | OFILL | OFDEL | NLDLY | CRDLY | TABDLY | BSDLY | VTDLY | FFDLY);

        termios.c_cflag &=~ (CSIZE | CSTOPB | PARENB | PARODD | CRTSCTS | CBAUD | CBAUDEX);
        termios.c_cflag |= config->seven_bit_bytes ? CS7 : CS8;
        termios.c_cflag |= config->stop_bits == 2 ? CSTOPB : 0;
        switch(config->parity) {
            case SERIAL_PARITY__COUNT:
            case SERIAL_PARITY_NONE: break;
            case SERIAL_PARITY_DEFAULT:
            case SERIAL_PARITY_EVEN: termios.c_cflag |= PARENB; break;
            case SERIAL_PARITY_ODD:  termios.c_cflag |= PARENB | PARODD; break;
        }
        termios.c_cflag |= config->use_rts_cts ? CRTSCTS : 0;
        termios.c_cflag |= CREAD | HUPCL | CLOCAL;

        termios.c_lflag |= (0);
        termios.c_lflag &=~ (ISIG | ICANON | ECHO | TOSTOP | IEXTEN);

        // non-blocking
        termios.c_cc[VMIN] = 0;
        termios.c_cc[VTIME] = 0;

        speed_t speed = convert_to_speed(config->baud_rate);
        cfsetispeed(&termios, speed);
        cfsetospeed(&termios, speed);

        if (tcsetattr(fd, TCSANOW, &termios) == -1) {
            ec = SERERROR_WRITE_CONFIG;
        }
    }

    tcflush(fd, TCIOFLUSH); // drop all current input and output bytes

    int flags = fcntl(fd, F_GETFL);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);

    return ec;
}


bool serial_close(SerialHandle* out_serial)
{
    bool ok = false;
    int fd = *out_serial;
    if (fd >= 0) {
        bool proceed;
#if ALLOW_CLOSING_STDIN == 0
        proceed = fd != 0;
#elif ALLOW_CLOSING_STDIN == 1
        proceed = true;
#elif ALLOW_CLOSING_STDIN == 2
        assert(fd != 0);
        proceed = true; // if asserts are disabled
#endif
        if (proceed) {
            int ret = close(fd);
            ok = (ret == 0);
        }
    }
    *out_serial = -1;
    return ok;
}

bool serial_wait(SerialHandle serial, int wait_type, int timeout_ms)
{
    int events = 0;
    if (wait_type & WAIT_READ)  events |= POLLIN | POLLPRI;
    if (wait_type & WAIT_WRITE) events |= POLLOUT;

    struct pollfd fds[1];
    fds[0].fd = serial;
    fds[0].events = events;
    int ret = poll(fds, 1, timeout_ms);
    return ret != 0;
}

enum SerialErrorCode serial_send(SerialHandle serial, const void* data, size_t size, size_t* bytes_sent)
{
    enum SerialErrorCode ret = SERERROR_NONE;
    ssize_t written;

write_more:
    written = write(serial, data, size);
    if (written == -1) {
        switch(errno) {
            case EINTR: goto write_more;
            case EAGAIN:
#if EWOULDBLOCK != EAGAIN
            case EWOULDBLOCK:
#endif
                ret = SERERROR_WOULD_BLOCK;
                break;
            default:
                ret = SERERROR_SEND_FAILED;
                break;
        }
    } else {
        if (bytes_sent) *bytes_sent = (size_t)written;
        if ((size_t)written < size) {
            ret = SERERROR_SEND_PARTIAL;
        }
    }
    return ret;
}

enum SerialErrorCode serial_receive(SerialHandle serial, void* data, size_t buffer_size, size_t* bytes_received)
{
    enum SerialErrorCode ec = SERERROR_NONE;
    size_t count_total = 0;
    ssize_t count_once = 0;
    size_t offset = 0;

read_more:
    while((count_once = read(serial, data + offset, buffer_size - offset)) > 0) {
        count_total += (size_t)count_once;
        offset += (size_t)count_once;
        assert(offset <= buffer_size);
        assert(count_total <= buffer_size);
        if (offset >= buffer_size) break;
    }
    if (count_total == 0 && count_once == -1) {
        switch(errno) {
            case EINTR: goto read_more;
            case EAGAIN:
#if EWOULDBLOCK != EAGAIN
            case EWOULDBLOCK:
#endif
                ec = SERERROR_WOULD_BLOCK;
                break;
            default:
                ec = SERERROR_RECEIVE_FAILED;
                break;
        }
    }

    if (bytes_received) *bytes_received = count_total;

    return ec;
}


static speed_t convert_to_speed(int baud_rate) {
    if (baud_rate < 0) baud_rate = 0;
    switch(baud_rate) {
        case 0:         return B9600; // Default value
        case 50:        return B50;
        case 75:        return B75;
        case 110:       return B110;
        case 134:       return B134;
        case 150:       return B150;
        case 200:       return B200;
        case 300:       return B300;
        case 600:       return B600;
        case 1200:      return B1200;
        case 1800:      return B1800;
        case 2400:      return B2400;
        case 4800:      return B4800;
        case 9600:      return B9600;
        case 19200:     return B19200;
        case 38400:     return B38400;
        case 57600:     return B57600;
        case 115200:    return B115200;
        case 230400:    return B230400;
        case 460800:    return B460800;
        case 500000:    return B500000;
        case 576000:    return B576000;
        case 921600:    return B921600;
        case 1000000:   return B1000000;
        case 1152000:   return B1152000;
        case 1500000:   return B1500000;
        case 2000000:   return B2000000;
        case 2500000:   return B2500000;
        case 3000000:   return B3000000;
        case 3500000:   return B3500000;
        case 4000000:   return B4000000;
    }
    // I think this works, even though posix doesn't say so?
    return baud_rate;
}

/*
------------------------------------------------------------------------------
This software is available under 2 licenses -- choose whichever you prefer.
------------------------------------------------------------------------------
ALTERNATIVE A - MIT License

Copyright (c) 2026 Nicholas Rixson

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
------------------------------------------------------------------------------
ALTERNATIVE B - Public Domain (www.unlicense.org)
This is free and unencumbered software released into the public domain.
Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
software, either in source code form or as a compiled binary, for any purpose,
commercial or non-commercial, and by any means.

In jurisdictions that recognize copyright laws, the author or authors of this
software dedicate any and all copyright interest in the software to the public
domain. We make this dedication for the benefit of the public at large and to
the detriment of our heirs and successors. We intend this dedication to be an
overt act of relinquishment in perpetuity of all present and future rights to
this software under copyright law.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
------------------------------------------------------------------------------
*/
