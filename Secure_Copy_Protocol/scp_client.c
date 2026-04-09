#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#define BUF_SIZE 65536

int main(int argc, char *argv[]) {
    if (argc != 4) {
        printf("Usage: %s <server_ip> <port> <source_file>\n", argv);
        exit(EXIT_FAILURE);
    }
    char *server_ip = argv[1];
    int port = atoi(argv[2]);
    char *source_file = argv[3];
    int sock;
    struct sockaddr_in addr;
    char buffer[BUF_SIZE];
    size_t bytes_read;

    SSL_library_init();
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    sock = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, server_ip, &addr.sin_addr);
    connect(sock, (struct sockaddr *)&addr, sizeof(addr));

    SSL *ssl = SSL_new(ctx);
    SSL_set_fd(ssl, sock);
    if (SSL_connect(ssl) <= 0) { ERR_print_errors_fp(stderr); exit(EXIT_FAILURE); }

    FILE *fin = fopen(source_file, "rb");
    while ((bytes_read = fread(buffer, 1, BUF_SIZE, fin)) > 0) {
        SSL_write(ssl, buffer, bytes_read);
    }
    fclose(fin);
    SSL_shutdown(ssl);
    SSL_free(ssl);
    close(sock);
    SSL_CTX_free(ctx);
    printf("File %s sent successfully.\n", source_file);
    return 0;
}
