#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define SOCK_PATH "echo_socket"

int main(void) {
    int s, s2;
    struct sockaddr_un local = {0};
    char str[100];

    if ((s = socket(AF_UNIX, SOCK_STREAM, 0)) == -1) {
        perror("socket");
        return 1;
    }

    local.sun_family = AF_UNIX;
    strcpy(local.sun_path, SOCK_PATH);
    unlink(local.sun_path);
    if (bind(s, (struct sockaddr *)&local, sizeof(local)) == -1) {
        perror("bind");
        return 1;
    }
    if (listen(s, 5) == -1) {
        perror("listen");
        return 1;
    }

    for (;;) {
        puts("Waiting for a connection...");
        if ((s2 = accept(s, NULL, NULL)) == -1) {
            perror("accept");
            return 1;
        }
        puts("Connected.");

        ssize_t n;
        while ((n = recv(s2, str, sizeof(str), 0)) > 0) {
            ssize_t sent = 0;
            while (sent < n) {
                ssize_t count = send(s2, str + sent, n - sent, MSG_NOSIGNAL);
                if (count <= 0) {
                    perror("send");
                    break;
                }
                sent += count;
            }
            if (sent < n) {
                break;
            }
        }
        if (n < 0) {
            perror("recv");
        }
        close(s2);
    }
}
