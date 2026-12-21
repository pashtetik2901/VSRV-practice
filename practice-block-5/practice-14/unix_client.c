#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define SOCK_PATH "echo_socket"

int main(void) {
    int s;
    struct sockaddr_un remote = {0};
    char str[100];

    if ((s = socket(AF_UNIX, SOCK_STREAM, 0)) == -1) {
        perror("socket");
        return 1;
    }
    remote.sun_family = AF_UNIX;
    strcpy(remote.sun_path, SOCK_PATH);
    if (connect(s, (struct sockaddr *)&remote, sizeof(remote)) == -1) {
        perror("connect");
        return 1;
    }
    puts("Connected. Enter a line, Ctrl+D to exit.");

    while (fgets(str, sizeof(str), stdin) != NULL) {
        size_t length = strlen(str);
        size_t sent = 0;
        while (sent < length) {
            ssize_t n = send(s, str + sent, length - sent, MSG_NOSIGNAL);
            if (n <= 0) {
                perror("send");
                return 1;
            }
            sent += n;
        }

        printf("echo> ");
        size_t received = 0;
        while (received < length) {
            ssize_t n = recv(s, str, length - received, 0);
            if (n <= 0) {
                if (n < 0) {
                    perror("recv");
                } else {
                    puts("Server closed connection");
                }
                close(s);
                return 1;
            }
            fwrite(str, 1, n, stdout);
            received += n;
        }
    }

    close(s);
    return 0;
}
