/// Generates two connected psuedo-terminals in Unix-like systems

#ifndef _XOPEN_SOURCE
    #define _XOPEN_SOURCE 600
#endif
#define _DEFAULT_SOURCE
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <stdbool.h>

#include <assert.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/poll.h>
#include <termios.h>

char* pty_new(int* fd_out)
{
    int fd = -1;
    fd = posix_openpt(O_RDWR | O_NOCTTY);
    if (fd == -1) {
        fprintf(stderr, "Could not open a new psuedo-terminal. %s\n", strerror(errno));
        goto fail;
    }

    if (grantpt(fd)) {
        fprintf(stderr, "Could not grantpt(): %s\n", strerror(errno));
        goto fail;
    }

    if (unlockpt(fd) == -1) {
        fprintf(stderr, "Could not unlockpt(): %s\n", strerror(errno));
        goto fail;
    }

    if (fcntl(fd, F_SETFL, O_NONBLOCK) == -1) {
        fprintf(stderr, "Failed to set non-blocking mode: %s\n", strerror(errno));
        goto fail;
    }

    struct termios term = {0};
    if (tcgetattr(fd, &term) == -1) {
        fprintf(stderr, "Failed to get termios settings: %s", strerror(errno));
        goto fail;
    }

    cfmakeraw(&term);

    if (tcsetattr(fd, 0, &term) == -1) {
        fprintf(stderr, "Failed to set termios settings: %s", strerror(errno));
        goto fail;
    }

    *fd_out = fd;
    return strdup(ptsname(fd));
fail:
    close(fd);
    return NULL;
}


bool pty_forward(int fd_source, int fd_sink)
{
    bool ok = false;
    char buffer[2048];
    for (;;) {
        ssize_t count = read(fd_source, buffer, sizeof(buffer));
        if (count == -1) {
            if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
                fprintf(stderr, "read(%d) failed: %d %s\n", fd_source, errno, strerror(errno));
                ok = false;
            } else {
                ok = true;
            }
            break;
        } else if(count > 0) {
            // fprintf(stderr, "Read %zu bytes from %d, writing to %d\n", count, fd_source, fd_sink);
            ok = true;
            if(write(fd_sink, buffer, count) == -1) {
                fprintf(stderr, "Failed to write bytes to %d. %s\n", fd_sink, strerror(errno));
            }
        } else if (count == 0) {
            break;
        }
    }
    return ok;
}

bool pty_reopen(int* fd, char* original_name)
{
    close(*fd);
    *fd = -1;
    char* new_name = pty_new(fd);
    if (new_name == NULL) {
        fprintf(stderr, "Failed to create a new file descriptor: %s", strerror(errno));
        return false;
    }
    if (strcmp(new_name, original_name) != 0) {
        fprintf(stderr, "File descriptor re-opened, but the name has changed. Was '%s', now '%s'\n", original_name, new_name);
        return false;
    }
    return true;
}


#include <pty.h>
bool pty_pair(int fd_out[2])
{
    if (openpty(&fd_out[0], &fd_out[1], NULL, NULL, NULL) == -1) {
        fprintf(stderr, "Failed to openpty(): %s\n", strerror(errno));
        return false;
    }
    return true;
}
