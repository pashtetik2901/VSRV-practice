#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int get_home_page(int socket_fd, const char *host) {
    char buffer[10000];
    const char *parts[] = {
        "GET / HTTP/1.0\r\nHost: ", host, "\r\nConnection: close\r\n\r\n"
    };

    for (int i = 0; i < 3; i++) {
        size_t length = strlen(parts[i]);
        size_t sent = 0;
        while (sent < length) {
            ssize_t n = send(socket_fd, parts[i] + sent, length - sent, MSG_NOSIGNAL);
            if (n <= 0) {
                perror("send");
                return 1;
            }
            sent += n;
        }
    }

    ssize_t n;
    while ((n = read(socket_fd, buffer, sizeof(buffer))) > 0) {
        fwrite(buffer, 1, n, stdout);
    }
    if (n < 0) {
        perror("read");
        return 1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s host [port]\n", argv[0]);
        return 1;
    }

    struct hostent *hostinfo = gethostbyname(argv[1]);
    if (hostinfo == NULL) {
        fprintf(stderr, "Host not found: %s\n", argv[1]);
        return 1;
    }
    struct sockaddr_in name = {0};
    name.sin_family = AF_INET;
    memcpy(&name.sin_addr, hostinfo->h_addr_list[0], sizeof(name.sin_addr));
    name.sin_port = htons(argc > 2 ? atoi(argv[2]) : 80);

    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd == -1) {
        perror("socket");
        return 1;
    }
    if (connect(socket_fd, (struct sockaddr *)&name, sizeof(name)) == -1) {
        perror("connect");
        close(socket_fd);
        return 1;
    }

    int result = get_home_page(socket_fd, argv[1]);
    close(socket_fd);
    return result;
}
