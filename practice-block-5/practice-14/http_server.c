#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8000

int main(void) {
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == -1) {
        perror("socket");
        return 1;
    }

    int reuse = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(PORT);

    if (bind(server, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close(server);
        return 1;
    }
    if (listen(server, 5) == -1) {
        perror("listen");
        close(server);
        return 1;
    }

    printf("HTTP server: http://127.0.0.1:%d\n", PORT);
    fflush(stdout);

    const char body[] = "<html><body><h1>Hello from C server!</h1></body></html>\n";
    char response[512];
    int response_length = snprintf(response, sizeof(response),
        "HTTP/1.0 200 OK\r\n"
        "Content-Type: text/html; charset=utf-8\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n\r\n%s", strlen(body), body);

    while (1) {
        int client = accept(server, NULL, NULL);
        if (client == -1) {
            perror("accept");
            continue;
        }

        char request[4096] = {0};
        size_t used = 0;
        while (used < sizeof(request) - 1 && strstr(request, "\r\n\r\n") == NULL) {
            ssize_t n = recv(client, request + used, sizeof(request) - 1 - used, 0);
            if (n <= 0) {
                break;
            }
            used += n;
            request[used] = '\0';
        }

        if (strstr(request, "\r\n\r\n") != NULL) {
            printf("Received request:\n%s", request);
            int sent = 0;
            while (sent < response_length) {
                ssize_t n = send(client, response + sent,
                                 response_length - sent, MSG_NOSIGNAL);
                if (n <= 0) {
                    perror("send");
                    break;
                }
                sent += n;
            }
        }
        close(client);
    }
}
