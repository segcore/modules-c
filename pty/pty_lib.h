#ifndef PTY_LIB_H
#define PTY_LIB_H

#include <stdbool.h>

/// Creates a new PTY, with returned name. Should be freed() when not needed.
char* pty_new(int* fd_out);

/// Forward data from source to sink
bool pty_forward(int fd_source, int fd_sink);

/// Create a new pty and compare against the original name.
/// Returns true only if successful and the name matches.
bool pty_reopen(int* fd, char* original_name);

/// Create a connected pair of pty file descriptors
bool pty_pair(int fd_out[2]);

#endif
