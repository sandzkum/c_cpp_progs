//Client (Sender):
// Compile with: gcc client.c -o client
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define SERVER_IP "127.0.0.1"
#define PORT 9000
#define CHUNK_SIZE (4 * 1024 * 1024) // 4 MB

typedef struct {
    int sockfd;
    FILE* fp;
    size_t file_size;
    size_t start;
    size_t end;
} WorkerArgs;

void* send_chunk(void* arg) {
    WorkerArgs* wargs = (WorkerArgs*)arg;
    char* buffer = malloc(CHUNK_SIZE);
    size_t offset = wargs->start;

    while (offset < wargs->end) {
        size_t bytes_to_read = CHUNK_SIZE;
        if (offset + bytes_to_read > wargs->end)
            bytes_to_read = wargs->end - offset;

        fseek(wargs->fp, offset, SEEK_SET);
        fread(buffer, 1, bytes_to_read, wargs->fp);

        // Protocol: send chunk offset, chunk size, then data
        write(wargs->sockfd, &offset, sizeof(offset));
        write(wargs->sockfd, &bytes_to_read, sizeof(bytes_to_read));
        write(wargs->sockfd, buffer, bytes_to_read);

        // Wait for ack
        size_t ack = 0;
        read(wargs->sockfd, &ack, sizeof(ack));
        if (ack != bytes_to_read) {
            fprintf(stderr, "Chunk ack mismatch\n");
        }

        offset += bytes_to_read;
    }
    free(buffer);
    close(wargs->sockfd);
    free(wargs);
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: %s <file-to-send>\n", argv[0]);
        return 1;
    }

    FILE* fp = fopen(argv[1], "rb");
    if (!fp) {
        perror("fopen");
        return 1;
    }

    fseek(fp, 0, SEEK_END);
    size_t file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    printf("File size: %zu bytes\n", file_size);

    size_t chunk_count = (file_size + CHUNK_SIZE - 1) / CHUNK_SIZE;
    size_t chunks_per_thread = (chunk_count / 4) + 1;

    pthread_t threads[4];

    for (int i = 0; i < 4; i++) {
        int sockfd = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in serv_addr = {0};
        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(PORT);
        inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr);

        if (connect(sockfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("connect");
            fclose(fp);
            return 1;
        }

        size_t start = i * chunks_per_thread * CHUNK_SIZE;
        size_t end = start + chunks_per_thread * CHUNK_SIZE;
        if (end > file_size) end = file_size;

        WorkerArgs* args = malloc(sizeof(WorkerArgs));
        args->sockfd = sockfd;
        args->fp = fp;
        args->file_size = file_size;
        args->start = start;
        args->end = end;

        pthread_create(&threads[i], NULL, send_chunk, args);
    }

    for (int i = 0; i < 4; i++)
        pthread_join(threads[i], NULL);

    fclose(fp);
    printf("File transfer complete.\n");
    return 0;
}
