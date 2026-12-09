#include "serial.h"

void serial_init(SerialHandle* out_serial)
{
    *out_serial = SERIAL_HANDLE_INVALID;
}

bool serial_valid(SerialHandle serial)
{
    return serial != SERIAL_HANDLE_INVALID;
}

const char* serial_strerror(enum SerialErrorCode code)
{
    switch(code) {
        case SERERROR_NONE:                     return "No error";
        case SERERROR_CONFIGURE_INVALID_DEVICE: return "Attempt to configure a serial port with no path and an invalid handle";
        case SERERROR_OPEN_FAILED:              return "Failed to open the serial port";
        case SERERROR_READ_CONFIG:              return "Failed to read the current serial port configuration";
        case SERERROR_WRITE_CONFIG:             return "Failed to modify the serial port configuration";
        case SERERROR_SEND_FAILED:              return "Failed to sent data over serial";
        case SERERROR_SEND_PARTIAL:             return "Partial data sent";
        case SERERROR_WOULD_BLOCK:              return "Operation would block";
        case SERERROR_RECEIVE_FAILED:           return "Serial receive failed";
    }
    return "InvalidSerialError";
}

const char* string_serial_parity(enum SerialParity parity)
{
    switch(parity) {
        case SERIAL_PARITY_DEFAULT: return "Default";
        case SERIAL_PARITY_NONE:    return "None";
        case SERIAL_PARITY_EVEN:    return "Even";
        case SERIAL_PARITY_ODD:     return "Odd";
        default: break;
    }
    return "InvalidParity";
}

const char* string_serial_parity_short(enum SerialParity parity)
{
    switch(parity) {
        case SERIAL_PARITY_DEFAULT: return "D";
        case SERIAL_PARITY_NONE:    return "N";
        case SERIAL_PARITY_EVEN:    return "E";
        case SERIAL_PARITY_ODD:     return "O";
        default: break;
    }
    return "?";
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
