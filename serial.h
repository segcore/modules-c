/**
 * serial.h - cross-platform serial port abstraction layer.
 * Supports Linux and Windows (though Windows' version needs testing)
 *
 * https://github.com/segcore/modules-c
 *
 * Licence: see end of file.

 Sample usage of the API flow:

    #include "serial.h"
    void serial_demo() {
        serial_open(&port, "/dev/ttyS0", &config);
    }
 */
#ifndef SEGCORE_SERIAL_H
#define SEGCORE_SERIAL_H

#include <stdbool.h>
#include <stddef.h>

#ifdef _WIN32
    typedef void* SerialHandle;
    #define SERIAL_HANDLE_INVALID  ((void*)0) //!< Invalid serial handle identifier
#else
    typedef int   SerialHandle;
    #define SERIAL_HANDLE_INVALID  -1 //!< Invalid serial handle identifier
#endif

// Flag combinations used when waiting for data
#ifndef WAIT_READ
    #define WAIT_ERROR 0x0  //!< Wait for error condition
    #define WAIT_READ  0x1  //!< Wait for reading to become available
    #define WAIT_WRITE 0x2  //!< Wait for writing to become available
    #define WAIT_ANY   (WAIT_READ | WAIT_WRITE) // !< Wait for reading or writing to become available
#endif

#define STOP_BITS_MIN  0 //!< Means the default value, of 1.
#define STOP_BITS_MAX  2 //!< Maximum number of stop bits supported, inclusive.

enum SerialParity {
    SERIAL_PARITY_DEFAULT = 0, //!< The default parity: Even for Modbus.
    SERIAL_PARITY_NONE = 1, //!< No parity bit used. Typically used with 2 stop bits.
    SERIAL_PARITY_EVEN = 2, //!< Even parity.
    SERIAL_PARITY_ODD = 3,  //!< Odd parity.
    SERIAL_PARITY__COUNT,   //!< The number of items in the enumeration. Not a valid parity setting.
};

enum SerialErrorCode {
    SERERROR_NONE,                     //!< No error
    SERERROR_CONFIGURE_INVALID_DEVICE, //!< Attempt to configure a serial port with no path and an invalid handle
    SERERROR_OPEN_FAILED,              //!< Failed to open the serial port
    SERERROR_READ_CONFIG,              //!< Failed to read the current serial port configuration
    SERERROR_WRITE_CONFIG,             //!< Failed to modify the serial port configuration
    SERERROR_SEND_FAILED,              //!< Failed to sent data over serial
    SERERROR_SEND_PARTIAL,             //!< Partial data sent
    SERERROR_WOULD_BLOCK,              //!< Operation would block
    SERERROR_RECEIVE_FAILED,           //!< Serial receive failed
};

typedef struct {
    int baud_rate; // 0=default, 9600
    int stop_bits; // 0=default=1, 1, or 2
    enum SerialParity parity;
    bool seven_bit_bytes; // Use 7 bit bytes (only makes sense for ASCII mode)
    bool use_rts_cts; // Use RTS/CTS Hardware flow control lines
} SerialConfig;


void serial_init(SerialHandle* out_serial); // Sets the handle to SERIAL_HANDLE_INVALID
bool serial_valid(SerialHandle serial);     // Checks if the handle is not SERIAL_HANDLE_INVALID

enum SerialErrorCode serial_open(SerialHandle* out_serial, const char* path, const SerialConfig* config);
bool serial_close(SerialHandle* out_serial);

/// Wait for a serial port to be able to send or receive data.
/// wait_type: See WAIT_READ family.
/// timeout_ms: <0 wait forever, 0 immediate response, >0 maximum milliseconds to wait
/// returns: true if the requested send or receive type will not block. false otherwise.
bool serial_wait(SerialHandle serial, int wait_type, int timeout_ms);

enum SerialErrorCode serial_send(SerialHandle serial, const void* data, size_t size, size_t* bytes_sent);
enum SerialErrorCode serial_receive(SerialHandle serial, void* data, size_t buffer_size, size_t* bytes_received);

const char* serial_strerror(enum SerialErrorCode code);
#define string_serial_error     serial_strerror
const char* string_serial_parity(enum SerialParity parity);
const char* string_serial_parity_short(enum SerialParity parity); //!< One-character version of parity

#endif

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
