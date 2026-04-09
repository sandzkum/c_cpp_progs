/*
Opens source file with open in read-only mode.
Opens or creates destination with write-only mode, truncating existing files.
Uses pread to read chunks at increasing offsets without changing the file pointer state.
Uses pwrite similarly for writing at the correct offset.
Handles partial writes by looping until the full chunk is written.
Closes both files safely, printing errors if any.
Returns 0 on success or -1 on failure.*/

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#define BUF_SIZE 65536  // 64KB buffer size

int copy(const char *dst, const char *src) {
    int src_fd = -1, dst_fd = -1;
    ssize_t bytesRead;
    off_t offset = 0;
    char buffer[BUF_SIZE];

    // Open source file for reading
    src_fd = open(src, O_RDONLY);
    if (src_fd < 0) {
        perror("Error opening source file");
        return -1;
    }

    // Open/create destination file for writing (truncate if exists), with 0644 permissions
    dst_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (dst_fd < 0) {
        perror("Error opening destination file");
        close(src_fd);
        return -1;
    }

    // Copy loop: read from src and write to dst incrementally using pread/pwrite
    while (1) {
        bytesRead = pread(src_fd, buffer, BUF_SIZE, offset);
        if (bytesRead < 0) {
            perror("Error reading source file");
            close(src_fd);
            close(dst_fd);
            return -1;
        }
        if (bytesRead == 0) // EOF
            break;

        ssize_t bytesWrittenTotal = 0;
        while (bytesWrittenTotal < bytesRead) {
            ssize_t bytesWritten = pwrite(dst_fd, buffer + bytesWrittenTotal,
                                          bytesRead - bytesWrittenTotal,
                                          offset + bytesWrittenTotal);
            if (bytesWritten < 0) {
                perror("Error writing destination file");
                close(src_fd);
                close(dst_fd);
                return -1;
            }
            bytesWrittenTotal += bytesWritten;
        }
        offset += bytesRead;
    }

    // Close files properly
    if (close(src_fd) < 0) {
        perror("Error closing source file");
        close(dst_fd);
        return -1;
    }
    if (close(dst_fd) < 0) {
        perror("Error closing destination file");
        return -1;
    }

    return 0;
}

// Example usage of copy function
int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <src> <dst>\n", argv[0]);
        return 1;
    }
    if (copy(argv[2], argv[1]) == 0) {
        printf("File copied successfully.\n");
        return 0;
    } else {
        fprintf(stderr, "File copy failed.\n");
        return 1;
    }
}
