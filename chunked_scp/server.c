/*
Designing and implementing a custom Secure Copy Protocol (SCP) command to efficiently transfer very large files (up to 1TB) over a network involves several key components and design considerations beyond just copying bytes. Below is a high-level design outline and a basic C program skeleton that demonstrates efficient large file transfer with concurrency, chunking, and secure transmission ideas. This can be further extended for encryption and resilience.

Key Design Considerations:
Chunked File Transfer:

Break large files into fixed-size chunks (e.g., 4MB, configurable).

This allows restarting from partial progress and parallel transmission.

Parallelism / Pipelining:

Use multiple worker threads or async IO to read, send, and write chunks concurrently.

Speeds up throughput by utilizing network and disk bandwidth fully.

Checksum and Integrity:

Compute checksum (e.g., SHA-256) per chunk to verify correctness.

Optionally, checksum the entire file after transfer.

Secure Transmission:

Use TLS/SSL or SSH tunnels for encryption/authentication.

For demonstration, plain TCP sockets are shown, but layered encryption can be added.

Resume Support:

Track chunks transferred; on failure or restart, resume from last successful chunk.

Maintain metadata on both client and server.

Flow Control / Congestion Handling:

Implement TCP-friendly flow control or rate limiting if needed.

Command Protocol:

Custom simple command protocol for handshake, chunk requests, responses, and transfer completion signals.

Simplified C Example: Client and Server Code Skeleton (Plain TCP, Chunked)
This example shows how to send chunks of a large file from client to server over TCP sockets concurrently with basic synchronization.
*/



//Server (Receiver):
// Compile with: gcc -pthread server.c -o server
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 9000
#define CHUNK_SIZE (4 * 1024 * 1024) // 4 MB chunks
#define MAX_WORKERS 4

typedef struct {
    int connfd;
    FILE* fp;
    pthread_mutex_t* file_mutex;
} WorkerArgs;

void* handle_client(void* arg) {
    WorkerArgs* wargs = (WorkerArgs*)arg;
    int connfd = wargs->connfd;
    FILE* fp = wargs->fp;
    pthread_mutex_t* file_mutex = wargs->file_mutex;
    free(wargs);

    char buffer[CHUNK_SIZE];
    ssize_t bytes_read;
    size_t offset = 0;

    // Protocol: client sends chunk offset (size_t), then chunk size (size_t), then chunk data
    while (1) {
        size_t chunk_offset, chunk_size;
        ssize_t n = read(connfd, &chunk_offset, sizeof(chunk_offset));
        if (n <= 0) break;
        n = read(connfd, &chunk_size, sizeof(chunk_size));
        if (n <= 0) break;
        if (chunk_size > CHUNK_SIZE) {
            fprintf(stderr, "Invalid chunk size\n");
            break;
        }

        size_t received = 0;
        while (received < chunk_size) {
            ssize_t nr = read(connfd, buffer + received, chunk_size - received);
            if (nr <= 0) {
                fprintf(stderr, "Connection closed prematurely\n");
                break;
            }
            received += nr;
        }

        // Write chunk data at correct offset with file locking
        pthread_mutex_lock(file_mutex);
        fseek(fp, chunk_offset, SEEK_SET);
        fwrite(buffer, 1, chunk_size, fp);
        pthread_mutex_unlock(file_mutex);

        // Send ack
        size_t ack = chunk_size;
        write(connfd, &ack, sizeof(ack));
    }
    close(connfd);
    return NULL;
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        exit(1);
    }

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd, (struct sockaddr*)&addr, sizeof(addr));
    listen(server_fd, 10);

    printf("Server listening on port %d\n", PORT);

    FILE* fp = fopen("received_file.bin", "wb+");
    if (!fp) {
        perror("fopen");
        exit(1);
    }

    pthread_mutex_t file_mutex = PTHREAD_MUTEX_INITIALIZER;

    while (1) {
        int connfd = accept(server_fd, NULL, NULL);
        if (connfd < 0) continue;

        pthread_t tid;
        WorkerArgs* args = malloc(sizeof(WorkerArgs));
        args->connfd = connfd;
        args->fp = fp;
        args->file_mutex = &file_mutex;

        pthread_create(&tid, NULL, handle_client, args);
        pthread_detach(tid);
    }

    fclose(fp);
    close(server_fd);
    pthread_mutex_destroy(&file_mutex);

    return 0;
}
