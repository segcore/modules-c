/// Generates two connected psuedo-terminals in Unix-like systems

#include "pty_lib.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>

#include <sys/poll.h>
#include <unistd.h>

static void link_me_maybe(const char* from, const char* to);

static void usage(const char* program_name) {
    program_name = program_name ? program_name : "./pty";
    printf("pty: create two connected psuedo-terminal pairs (e.g. emulating connected serial ports)\n");
    printf("Usage: %s [-s symlink-name]...\n", program_name);
    printf("\n");
}


static void reopen(int* fd, char* original_name)
{
    if (!pty_reopen(fd, original_name)) {
        exit(3);
    }
}


int main(int argc, char** argv)
{
    const char* linkpath[2] = {"s0", "s1"};
    int linkindex = 0;

    // arg parsing
    for (int i = 1; i < argc; i++) {
        const char* arg = argv[i];
        if (strcmp(arg, "-s") == 0) {
            if (linkindex >= 2) {
                fprintf(stderr, "Too many link names. Max 2.\n");
                return 1;
            }
            linkpath[linkindex++] = argv[++i];
        } else {
            fprintf(stderr, "Unknown command line argument: %s\n", arg);
            usage(argv[0]);
            return 1;
        }
    }

    // do it
    struct pollfd poll_fds[2] = {{0}};
    poll_fds[0].events = POLLIN | POLLPRI;
    poll_fds[1].events = POLLIN | POLLPRI;
    int* fd1 = &poll_fds[0].fd;
    int* fd2 = &poll_fds[1].fd;

    // Slave can now open
    char* name1 = pty_new(fd1);
    if (name1 == NULL) return 1;
    char* name2 = pty_new(fd2);
    if (name2 == NULL) return 1;

    printf("%s\n%s\n", name1, name2);
    link_me_maybe(name1, linkpath[0]);
    link_me_maybe(name2, linkpath[1]);

    for (;;) {
        if (poll(poll_fds, 2, -1) == -1) {
            fprintf(stderr, "poll() failed: %s\n", strerror(errno));
            return 2;
        }

        if (!pty_forward(*fd1, *fd2)) reopen(fd1, name1);
        if (!pty_forward(*fd2, *fd1)) reopen(fd2, name2);
    }
}

static void link_me_maybe(const char* to, const char* from) {
    if (from && to && *from && *to) {
        if (symlink(to, from) != 0) {
            fprintf(stderr, "Failed to create symlink %s -> %s: %s\n", from, to, strerror(errno));
        } else {
            printf("%s -> %s\n", from, to);
        }
    }
}
