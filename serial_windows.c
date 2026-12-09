#include "serial.h"

#include <string.h>
#include <stdio.h>
#include <synchapi.h>
#include <winerror.h>

typedef void* HWND; // Avoid including the whole <windows.h>

#include <fileapi.h>
#include <handleapi.h>
#include <winbase.h>

static bool handle_ok(void* handle) { return handle != NULL && handle != INVALID_HANDLE_VALUE; }

enum SerialErrorCode serial_open(SerialHandle* out_serial, const char* path, const SerialConfig* config)
{
    enum SerialErrorCode ec = SERERROR_NONE;
    HANDLE handle = INVALID_HANDLE_VALUE;
    if (path == NULL) {
        handle = *out_serial;
        if (!handle_ok(handle)) {
            return SERERROR_CONFIGURE_INVALID_DEVICE;
        }
    } else {
        char pathbuf[64];
        const char* effective_path = path;
        if (strpbrk(path, "/\\") == NULL) {
            int len = snprintf(pathbuf, sizeof(pathbuf), "\\\\.\\%s", path);
            if (len < 0 || (size_t)len >= sizeof(pathbuf)) {
                return SERERROR_OPEN_FAILED;
            }
            effective_path = pathbuf;
        }
        handle = CreateFileA (effective_path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (handle == INVALID_HANDLE_VALUE) {
            return SERERROR_OPEN_FAILED;
        }
    }

    DCB term = {0};
    if (GetCommState(handle, &term)) {
        term.DCBlength = sizeof(DCB);
        term.BaudRate = config->baud_rate;
        term.fBinary = TRUE;
        term.fParity = FALSE; // Check parity
        term.fOutxCtsFlow = config->use_rts_cts ? TRUE : FALSE;
        term.fDtrControl = config->use_rts_cts ? DTR_CONTROL_HANDSHAKE : DTR_CONTROL_ENABLE; // Not sure
        term.fDsrSensitivity = FALSE; // Not sure
        // term.fTXContinueOnXoff = ?;
        term.fOutX = FALSE;
        term.fInX = FALSE;
        term.fNull = FALSE;
        term.fRtsControl = config->use_rts_cts ? RTS_CONTROL_TOGGLE : RTS_CONTROL_ENABLE;
        term.fAbortOnError = FALSE;
        term.ByteSize = config->seven_bit_bytes ? 7 : 8;
        switch(config->parity) {
            case SERIAL_PARITY_NONE: term.Parity = NOPARITY; break;
            case SERIAL_PARITY_DEFAULT:
            case SERIAL_PARITY_EVEN: term.Parity = EVENPARITY; break;
            case SERIAL_PARITY_ODD:  term.Parity = ODDPARITY; break;
            case SERIAL_PARITY__COUNT: break;
        }
        term.StopBits = (config->stop_bits <= 1) ? ONESTOPBIT : TWOSTOPBITS;

        if (!SetCommState(handle, &term)) {
            ec = SERERROR_WRITE_CONFIG;
        }
    } else {
        ec = SERERROR_READ_CONFIG;
    }

    PurgeComm(handle, PURGE_RXCLEAR | PURGE_TXCLEAR);

    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout = MAXDWORD;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.ReadTotalTimeoutConstant = 0;
    timeouts.WriteTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 0;
    if (!SetCommTimeouts(handle, &timeouts)) {
        // same error code as earlier
        ec = SERERROR_WRITE_CONFIG;
    }

    *out_serial = handle;

    return ec;
}


bool serial_close(SerialHandle* out_serial)
{
    bool ok = false;
    if (handle_ok(*out_serial)) {
        CloseHandle(*out_serial);
        *out_serial = INVALID_HANDLE_VALUE;
        ok = true;
    }
    return ok;
}


bool serial_wait(SerialHandle serial, int wait_type, int timeout_ms)
{
    bool ok = false;
    // TODO: Does WaitForSingleObject work? Do we need to use WaitCommEvent()?
    //       But this has no timeout and requires overlapped IO.
    //       May have to rewrite it with overlapped IO

    // I can't see any way to know if write will block, but it usually will not
    if (wait_type & WAIT_WRITE) {
        return true;
    }

    int wait_flags = 0;
    if (wait_type & WAIT_READ) wait_flags |= EV_RXCHAR;

    COMSTAT info;
    if (ClearCommError(serial, NULL, &info)) {
        if ((wait_type & WAIT_READ) && info.cbInQue > 0) return true;
    } else {
        // An error... maybe the serial port is invalid? so mark as ready
        return true;
    }

    // Sounds like there is a race condition here between "is there data available"
    // and "wait for next byte" in that in between these two calls, if a byte arrives,
    // we would not be able to notice it.

    SetCommMask(serial, wait_flags);
    DWORD dwTimeout = timeout_ms < 0 ? INFINITE : (DWORD)timeout_ms;
    DWORD which_event_occurred;
    if (WaitCommEvent(serial, &which_event_occurred, NULL)) {
        ok = true;
    }

    return ok;
}


enum SerialErrorCode serial_send(SerialHandle serial, const void* data, size_t size, size_t* bytes_sent)
{
    enum SerialErrorCode ec = SERERROR_SEND_FAILED;
    size_t written_total = 0;
    DWORD written_once = 0;
    while (written_total < size) {
        if (WriteFile(serial, data + written_total, size - written_total, &written_once, NULL)) {
            written_total += written_once;
            if (written_total == size) {
                ec = SERERROR_NONE;
            } else {
                ec = SERERROR_SEND_PARTIAL;
            }
        } else {
            // Use the last error code set
            break;
        }
    }
    if (bytes_sent) *bytes_sent = written_total;
    return ec;
}


enum SerialErrorCode serial_receive(SerialHandle serial, void* data, size_t buffer_size, size_t* bytes_received)
{
    enum SerialErrorCode ec = SERERROR_WOULD_BLOCK;
    size_t count_total = 0;
    DWORD count_once = 0;
    while (count_total < buffer_size) {
        if (ReadFile(serial, data + count_total, buffer_size - count_total, &count_once, NULL)) {
            if (count_once == 0) break; // No data available
            count_total += count_once;
            ec = SERERROR_NONE;
        } else {
            ec = SERERROR_RECEIVE_FAILED;
        }
    }
    if (bytes_received) *bytes_received = count_total;
    return ec;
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
