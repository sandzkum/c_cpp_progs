#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#define BUF_SIZE 65536   // 64KB buffer

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <port> <target_file>\n", argv);
        exit(EXIT_FAILURE);
    }
    int port = atoi(argv[1]);
    char *target_file = argv[2];
    int server_fd, client_fd;
    struct sockaddr_in addr;
    char buffer[BUF_SIZE];
    size_t bytes_read;

    SSL_library_init();
    SSL_CTX *ctx = SSL_CTX_new(TLS_server_method());
    // Set cert and key
    SSL_CTX_use_certificate_file(ctx, "server.crt", SSL_FILETYPE_PEM);
    SSL_CTX_use_PrivateKey_file(ctx, "server.key", SSL_FILETYPE_PEM);
    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    bind(server_fd, (struct sockaddr *)&addr, sizeof(addr));
    listen(server_fd, 1);
    printf("Waiting for connection on port %d...\n", port);
    client_fd = accept(server_fd, NULL, NULL);

    SSL *ssl = SSL_new(ctx);
    SSL_set_fd(ssl, client_fd);
    if (SSL_accept(ssl) <= 0) { ERR_print_errors_fp(stderr); exit(EXIT_FAILURE); }

    FILE *fout = fopen(target_file, "wb");
    while ((bytes_read = SSL_read(ssl, buffer, BUF_SIZE)) > 0) {
        fwrite(buffer, 1, bytes_read, fout);
    }
    fclose(fout);
    SSL_shutdown(ssl);
    SSL_free(ssl);
    close(client_fd);
    close(server_fd);
    SSL_CTX_free(ctx);
    printf("File received and saved as %s\n", target_file);
    return 0;
}
